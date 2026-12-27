#include "Widgets/PrismKeySelector.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismKeyChip.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismKeySelectorPrivate
{
	/** Seconds between two refusal sounds of one wait. */
	constexpr double RefusedSoundGap = 0.5;

	/** The one selector waiting for a key: starting another stops it. */
	TWeakObjectPtr<UPrismKeySelector> ActiveSelector;

	/**
	 * Gives every press to the waiting selector, before anything else in the game sees it: the first of the Game
	 * pre-processors. CommonUI's device tracking (PreGame) still runs first, so key names follow the device in use.
	 * Mouse buttons come here wherever the cursor is, not only over the selector.
	 */
	class FInputProcessor : public IInputProcessor
	{
	public:
		explicit FInputProcessor(UPrismKeySelector& InOwner) : Owner(&InOwner) {}

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override
		{
			if (UPrismKeySelector* Selector = Owner.Get())
			{
				Selector->TickListening(DeltaTime);
			}
		}

		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			UPrismKeySelector* Selector = Owner.Get();
			return Selector && Selector->HandleCapturedKeyDown(InKeyEvent.GetKey(), InKeyEvent.IsRepeat());
		}

		virtual bool HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			UPrismKeySelector* Selector = Owner.Get();
			return Selector && Selector->HandleCapturedKeyUp(InKeyEvent.GetKey());
		}

		// Sticks and triggers would move focus or the analog cursor; their button presses arrive as key downs.
		virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override
		{
			return Owner.IsValid();
		}

		virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
		{
			UPrismKeySelector* Selector = Owner.Get();
			return Selector && Selector->HandleCapturedKeyDown(MouseEvent.GetEffectingButton(), false);
		}

		// A second press inside the double-click time arrives as a double click, not a button down.
		virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override
		{
			return HandleMouseButtonDownEvent(SlateApp, MouseEvent);
		}

		virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override
		{
			UPrismKeySelector* Selector = Owner.Get();
			if (!Selector)
			{
				return false;
			}
			const float Delta = InWheelEvent.GetWheelDelta();
			if (Delta != 0.f)
			{
				Selector->HandleCapturedKeyDown(Delta > 0.f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown, false);
			}
			// A gesture with no wheel turn would still scroll what is under the cursor.
			return true;
		}

		virtual const TCHAR* GetDebugName() const override { return TEXT("PrismKeySelector"); }

	private:
		TWeakObjectPtr<UPrismKeySelector> Owner;
	};
}

UPrismKeySelector::UPrismKeySelector(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ListeningText = LOCTEXT("KeySelectorListening", "Press a key");
	EmptyText = LOCTEXT("KeySelectorEmpty", "Unbound");
	CancelKeys = { EKeys::Escape, EKeys::Gamepad_Special_Left };
}

void UPrismKeySelector::BuildDefaultWidgetTree()
{
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	PrismKeyChip::FParts Parts;
	UOverlay* ChipRoot = PrismKeyChip::Build(*WidgetTree, { TEXT("ChipFrame"), TEXT("Chip"), TEXT("TimeoutFill"), TEXT("KeyText"), TEXT("KeyIcon") }, Parts);
	// The chip spans the button, so selectors of one width line up their chips too.
	NewBackground->SetContentAlignment(HAlign_Fill, VAlign_Center);
	NewBackground->SetContent(PrismKeyChip::BuildRow(*WidgetTree, *ChipRoot, Modifiers));

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	Chip = Parts.Chip;
	TimeoutFill = Parts.Fill;
	KeyText = Parts.Text;
	KeyIcon = Parts.Icon;
}

bool UPrismKeySelector::UsesForegroundColor() const
{
	// The key's text takes the chip's text colour, never the foreground.
	return !PrismNativeTree::IsNativeClass(*this);
}

const FPrismKeySelectorLook& UPrismKeySelector::GetEffectiveLook() const
{
	return PrismStyle ? PrismStyle->Look : Look;
}

void UPrismKeySelector::RefreshStyle()
{
	const FPrismKeySelectorLook& Effective = GetEffectiveLook();
	if (Background)
	{
		Background->SetLook(Effective.Button);
		Background->SetContentPadding(Effective.Padding, Effective.PaddingTokens);
		FPrismSizeConstraints Constraints = Background->GetSizeConstraints();
		Constraints.bOverrideMinWidth = Effective.MinWidth > 0.f;
		Constraints.MinWidth = Effective.MinWidth;
		Background->SetSizeConstraints(Constraints);
	}
	PrismKeyChip::ApplyLook(GetChipLook(), { Chip, TimeoutFill, KeyText, KeyIcon });
	RefreshKeyText();
	RefreshTimeoutFill();
}

FPrismKeyHintLook UPrismKeySelector::GetChipLook() const
{
	FPrismKeyHintLook Result = GetEffectiveLook().Chip;
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	if (KeyIcon && UPrismKeyGlyphs::Get(Theme).HasIcons())
	{
		// An icon is higher than text. The chip keeps its room, so nothing below moves while the selector waits for a key,
		// and selectors with and without an icon are of one height.
		Result.MinSize.Y = FMath::Max(Result.MinSize.Y, Result.IconSize.Resolve(Theme));
	}
	return Result;
}

void UPrismKeySelector::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	// Waiting for a key is shown as the look's Selected state: CommonUI's own selection would make clicks toggle it.
	if (bListening)
	{
		EnumAddFlags(States, EPrismWidgetState::Selected);
	}
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
}

void UPrismKeySelector::NativeOnClicked()
{
	Super::NativeOnClicked();
	StartListening();
}

void UPrismKeySelector::NativeDestruct()
{
	// Gone from the screen: stop taking the player's input. Listeners still hear that waiting ended (a settings screen
	// that blocks Back while a key is awaited); no key is chosen, so neither Key Selected nor Cancelled fires.
	if (bListening)
	{
		bListening = false;
		if (InputProcessor && FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
		}
		InputProcessor.Reset();
		if (PrismKeySelectorPrivate::ActiveSelector.Get() == this)
		{
			PrismKeySelectorPrivate::ActiveSelector.Reset();
		}
		OnListeningChanged.Broadcast(false);
	}
	Super::NativeDestruct();
}

void UPrismKeySelector::StartListening()
{
	if (bListening || IsDesignTime() || !GetIsEnabled() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	if (UPrismKeySelector* Other = PrismKeySelectorPrivate::ActiveSelector.Get())
	{
		Other->CancelListening();
	}

	FPrismKeyCaptureRules Rules;
	Rules.AcceptedKeys = AcceptedKeys;
	Rules.bAllowCombos = bAllowCombos;
	Rules.BlockedKeys = BlockedKeys;
	Rules.CancelKeys = CancelKeys;
	Capture.Begin(Rules);

	InputProcessor = MakeShared<PrismKeySelectorPrivate::FInputProcessor>(*this);
	FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor, FInputPreprocessorRegistrationKey{ EInputPreProcessorType::Game, 0 });
	PrismKeySelectorPrivate::ActiveSelector = this;
	bListening = true;
	TimeLeft = TimeoutSeconds;
	LastRefusedSoundTime = -1.0;

	UpdateStates(/*bAnimate*/ true);
	RefreshKeyText();
	RefreshTimeoutFill();
	OnListeningChanged.Broadcast(true);
}

void UPrismKeySelector::CancelListening()
{
	if (bListening)
	{
		StopListening();
		OnCancelled.Broadcast();
	}
}

void UPrismKeySelector::StopListening()
{
	if (!bListening)
	{
		return;
	}
	bListening = false;
	if (InputProcessor && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
	}
	InputProcessor.Reset();
	if (PrismKeySelectorPrivate::ActiveSelector.Get() == this)
	{
		PrismKeySelectorPrivate::ActiveSelector.Reset();
	}

	UpdateStates(/*bAnimate*/ true);
	RefreshKeyText();
	RefreshTimeoutFill();
	OnListeningChanged.Broadcast(false);
}

bool UPrismKeySelector::HandleCapturedKeyDown(const FKey& Key, bool bIsRepeat)
{
	if (!bListening)
	{
		return false;
	}
	switch (Capture.KeyDown(Key, bIsRepeat))
	{
		case EPrismKeyCaptureResult::Selected:
			AcceptCapturedKey();
			break;
		case EPrismKeyCaptureResult::Cancelled:
			CancelListening();
			PrismSounds::Play(*this, GetEffectiveLook().CancelledSound);
			break;
		case EPrismKeyCaptureResult::ModifiersChanged:
			RefreshKeyText();
			break;
		default:
			// A stick moved about refuses at every direction it crosses, many times a second.
			if (const double Now = PrismSounds::GetTime(); !bIsRepeat && (LastRefusedSoundTime < 0.0 || Now - LastRefusedSoundTime >= PrismKeySelectorPrivate::RefusedSoundGap))
			{
				LastRefusedSoundTime = Now;
				PrismSounds::Play(*this, GetEffectiveLook().RefusedSound);
			}
			break;
	}
	// Every press is used up while waiting, chosen or not: a refused key must not act on what is behind.
	return true;
}

bool UPrismKeySelector::HandleCapturedKeyUp(const FKey& Key)
{
	// Releases of keys held before waiting began go on, so the button that started it is released normally.
	if (!bListening || !Capture.IsHeld(Key))
	{
		return false;
	}
	switch (Capture.KeyUp(Key))
	{
		case EPrismKeyCaptureResult::Selected:
			AcceptCapturedKey();
			break;
		case EPrismKeyCaptureResult::ModifiersChanged:
			RefreshKeyText();
			break;
		default:
			break;
	}
	return true;
}

void UPrismKeySelector::TickListening(float DeltaTime)
{
	if (!bListening || TimeoutSeconds <= 0.f)
	{
		return;
	}
	TimeLeft -= DeltaTime;
	if (TimeLeft <= 0.f)
	{
		CancelListening();
		PrismSounds::Play(*this, GetEffectiveLook().CancelledSound);
	}
	else
	{
		RefreshTimeoutFill();
	}
}

float UPrismKeySelector::GetTimeLeftFraction() const
{
	return bListening && TimeoutSeconds > 0.f ? FMath::Clamp(TimeLeft / TimeoutSeconds, 0.f, 1.f) : 0.f;
}

FText UPrismKeySelector::GetKeyText() const
{
	const FText& Separator = GetEffectiveLook().ComboSeparator;
	if (bListening)
	{
		// A combo being pressed shows as it grows: "Ctrl + Shift + ...".
		return Capture.HasHeldModifiers() ? PrismKeyChip::GetChordLabel(Capture.GetHeldModifiers(), Separator, *this) : ListeningText;
	}
	return SelectedKey.Key.IsValid() ? PrismKeyChip::GetChordLabel(SelectedKey, Separator, *this) : EmptyText;
}

void UPrismKeySelector::RefreshKeyText()
{
	const FSimpleDelegate OnIconLoaded = FSimpleDelegate::CreateUObject(this, &UPrismKeySelector::RefreshKeyText);
	FInputChord Shown = SelectedKey;
	if (bListening)
	{
		Shown = Capture.HasHeldModifiers() ? Capture.GetHeldModifiers() : FInputChord();
	}
	TArray<FKey> ModifierKeys;
	if (Modifiers)
	{
		if (GetEffectiveLook().bChipPerKey && (bListening || Shown.Key.IsValid()))
		{
			ModifierKeys = PrismKeyChip::GetModifiers(Shown);
		}
		PrismKeyChip::ShowModifiers(*Modifiers, ModifierKeys, GetChipLook(), *this, /*bChipBehindIcon*/ true, OnIconLoaded);
	}

	// On one chip a combo and the waiting text stay text: "Ctrl + H" names two keys and the separator between them.
	const bool bOwnChip = !ModifierKeys.IsEmpty();
	const bool bIconFits = Shown.Key.IsValid() && (bOwnChip || !Shown.HasAnyModifierKeys());
	UObject* Icon = bIconFits ? PrismKeyChip::GetKeyIcon(Shown.Key, *this, OnIconLoaded) : nullptr;
	const FText Text = bOwnChip ? PrismKeyChip::GetChordLabel(FInputChord(Shown.Key), FText::GetEmpty(), *this) : GetKeyText();
	PrismKeyChip::ShowKey({ Chip, TimeoutFill, KeyText, KeyIcon }, Text, Icon);
}

void UPrismKeySelector::RefreshTimeoutFill()
{
	PrismKeyChip::SetFill(TimeoutFill, GetTimeLeftFraction());
}

void UPrismKeySelector::AcceptCapturedKey()
{
	const FInputChord Chosen = Capture.GetChord();
	const bool bChanged = SelectedKey != Chosen;
	SelectedKey = Chosen;
	StopListening();
	if (bChanged)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedKey);
	}
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	OnKeySelected.Broadcast(Chosen);
	// A listener that refuses the key (a conflict) may have said so already.
	if (PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, GetEffectiveLook().SelectedSound);
	}
}

void UPrismKeySelector::SetSelectedKey(FInputChord InSelectedKey)
{
	const bool bChanged = SelectedKey != InSelectedKey;
	SelectedKey = InSelectedKey;
	RefreshKeyText();
	if (bChanged)
	{
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedKey);
	}
}

void UPrismKeySelector::SetAcceptedKeys(EPrismAcceptedKeys InAcceptedKeys)
{
	AcceptedKeys = InAcceptedKeys;
}

void UPrismKeySelector::SetAllowCombos(bool bInAllowCombos)
{
	bAllowCombos = bInAllowCombos;
}

void UPrismKeySelector::SetBlockedKeys(const TArray<FKey>& InBlockedKeys)
{
	BlockedKeys = InBlockedKeys;
}

void UPrismKeySelector::SetPrismStyle(UPrismKeySelectorStyle* InStyle)
{
	if (PrismStyle != InStyle)
	{
		PrismStyle = InStyle;
		RefreshStyle();
	}
}

void UPrismKeySelector::SetLook(const FPrismKeySelectorLook& InLook)
{
	Look = InLook;
	RefreshStyle();
}

#undef LOCTEXT_NAMESPACE
