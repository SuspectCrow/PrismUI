#include "Widgets/PrismKeyHint.h"

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/Overlay.h"
#include "CommonInputSubsystem.h"
#include "CommonUITypes.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismKeyChip.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismKeyHintPrivate
{
	/** The text opacity of an action's name shown in the designer in place of its key. */
	constexpr float DesignerNameOpacity = 0.6f;
}

bool UPrismKeyHint::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismKeyHint::BuildDefaultWidgetTree()
{
	PrismKeyChip::FParts Parts;
	UOverlay* ChipRoot = PrismKeyChip::Build(*WidgetTree, { TEXT("Chip"), TEXT("Background"), TEXT("HoldFill"), TEXT("KeyText"), TEXT("KeyIcon") }, Parts);
	WidgetTree->RootWidget = PrismKeyChip::BuildRow(*WidgetTree, *ChipRoot, Modifiers);
	Background = Parts.Chip;
	HoldFill = Parts.Fill;
	KeyText = Parts.Text;
	KeyIcon = Parts.Icon;
}

TSharedRef<SWidget> UPrismKeyHint::RebuildWidget()
{
	TSharedRef<SWidget> Result = Super::RebuildWidget();
	ThemeBinding.Bind(this);
	ApplyLook();
	RefreshKey();
	return Result;
}

void UPrismKeyHint::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyLook();
	RefreshKey();
}

void UPrismKeyHint::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

#if WITH_EDITOR
const FText UPrismKeyHint::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

void UPrismKeyHint::HandleThemeChanged()
{
	ApplyLook();
	// The theme may name its keys its own way.
	RefreshKey();
}

void UPrismKeyHint::NativeConstruct()
{
	Super::NativeConstruct();
	// A key that follows an action changes with the device in use and with the player's mappings.
	if (const ULocalPlayer* Player = GetOwningLocalPlayer())
	{
		if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(Player))
		{
			InputMethodChangedHandle = InputSubsystem->OnInputMethodChangedNative.AddUObject(this, &UPrismKeyHint::HandleInputMethodChanged);
		}
		if (UEnhancedInputLocalPlayerSubsystem* EnhancedInput = Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			EnhancedInput->ControlMappingsRebuiltDelegate.AddUniqueDynamic(this, &UPrismKeyHint::HandleMappingsRebuilt);
		}
	}
	RefreshKey();
}

void UPrismKeyHint::NativeDestruct()
{
	if (const ULocalPlayer* Player = GetOwningLocalPlayer())
	{
		if (UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(Player))
		{
			InputSubsystem->OnInputMethodChangedNative.Remove(InputMethodChangedHandle);
		}
		if (UEnhancedInputLocalPlayerSubsystem* EnhancedInput = Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			EnhancedInput->ControlMappingsRebuiltDelegate.RemoveDynamic(this, &UPrismKeyHint::HandleMappingsRebuilt);
		}
	}
	InputMethodChangedHandle.Reset();
	Super::NativeDestruct();
}

void UPrismKeyHint::HandleInputMethodChanged(ECommonInputType InputType)
{
	RefreshKey();
}

void UPrismKeyHint::HandleMappingsRebuilt()
{
	RefreshKey();
}

void UPrismKeyHint::SetKey(FKey InKey)
{
	Source = EPrismKeyHintSource::Key;
	Key = InKey;
	RefreshKey();
}

void UPrismKeyHint::SetInputAction(UInputAction* InInputAction)
{
	Source = EPrismKeyHintSource::InputAction;
	InputAction = InInputAction;
	RefreshKey();
}

void UPrismKeyHint::SetCombo(FInputChord InCombo)
{
	Source = EPrismKeyHintSource::Combo;
	Combo = InCombo;
	RefreshKey();
}

FText UPrismKeyHint::GetKeyText() const
{
	if (Source == EPrismKeyHintSource::Combo)
	{
		return PrismKeyChip::GetChordLabel(Combo, INVTEXT(" + "), *this);
	}
	return KeyText ? KeyText->GetText() : PrismKeyChip::GetKeyLabel(DisplayedKey, *this);
}

void UPrismKeyHint::RefreshKey()
{
	const ULocalPlayer* Player = GetOwningLocalPlayer();
	FText Label;
	bool bShow = true;
	bool bDesignerName = false;
	const FSimpleDelegate OnIconLoaded = FSimpleDelegate::CreateUObject(this, &UPrismKeyHint::RefreshKey);
	const TArray<FKey> ModifierKeys = Source == EPrismKeyHintSource::Combo ? PrismKeyChip::GetModifiers(Combo) : TArray<FKey>();
	if (Modifiers)
	{
		PrismKeyChip::ShowModifiers(*Modifiers, ModifierKeys, GetEffectiveLook(), *this, /*bChipBehindIcon*/ false, OnIconLoaded);
	}
	const bool bOnOneChip = !Modifiers && !ModifierKeys.IsEmpty();
	if (Source == EPrismKeyHintSource::Key)
	{
		DisplayedKey = Key;
		Label = PrismKeyChip::GetKeyLabel(DisplayedKey, *this);
	}
	else if (Source == EPrismKeyHintSource::Combo)
	{
		DisplayedKey = Combo.Key;
		Label = bOnOneChip ? GetKeyText() : PrismKeyChip::GetKeyLabel(DisplayedKey, *this);
		bShow = DisplayedKey.IsValid();
	}
	else if (Player && InputAction)
	{
		const UCommonInputSubsystem* InputSubsystem = UCommonInputSubsystem::Get(Player);
		const ECommonInputType InputType = InputSubsystem ? InputSubsystem->GetCurrentInputType() : ECommonInputType::MouseAndKeyboard;
		DisplayedKey = CommonUI::GetFirstKeyForInputType(Player, InputType, InputAction);
		Label = PrismKeyChip::GetKeyLabel(DisplayedKey, *this);
		// Nothing to press on this device: no empty chip.
		bShow = DisplayedKey.IsValid();
	}
	else
	{
		// No player (the designer, a preview): there are no mappings to ask, so the chip names the action.
		DisplayedKey = FKey();
		Label = InputAction ? (InputAction->ActionDescription.IsEmpty() ? FText::FromName(InputAction->GetFName()) : InputAction->ActionDescription) : FText::GetEmpty();
		bShow = InputAction != nullptr;
		if (IsDesignTime() && !Label.IsEmpty())
		{
			// In the designer the name stands in brackets and fades, so nobody takes it for what the player reads.
			Label = FText::Format(INVTEXT("[{0}]"), Label);
			bDesignerName = true;
		}
	}

	UObject* Icon = bOnOneChip ? nullptr : PrismKeyChip::GetKeyIcon(DisplayedKey, *this, OnIconLoaded);
	const bool bIconShown = PrismKeyChip::ShowKey({ Background, HoldFill, KeyText, KeyIcon }, Label, Icon);
	if (KeyText)
	{
		KeyText->SetRenderOpacity(bDesignerName ? PrismKeyHintPrivate::DesignerNameOpacity : 1.f);
	}
	if (Background && KeyIcon)
	{
		// A key's icon draws its own key cap or button.
		Background->SetVisibility(bIconShown ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (UWidget* Root = WidgetTree ? WidgetTree->RootWidget : nullptr)
	{
		Root->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UPrismKeyHint::SetHoldProgress(float InProgress)
{
	HoldProgress = FMath::Clamp(InProgress, 0.f, 1.f);
	ApplyHoldProgress();
}

void UPrismKeyHint::ApplyHoldProgress()
{
	PrismKeyChip::SetFill(HoldFill, HoldProgress);
}

void UPrismKeyHint::SetStyle(UPrismKeyHintStyle* InStyle)
{
	Style = InStyle;
	ApplyLook();
	RefreshKey();
}

void UPrismKeyHint::SetLook(const FPrismKeyHintLook& InLook)
{
	Look = InLook;
	ApplyLook();
	RefreshKey();
}

const FPrismKeyHintLook& UPrismKeyHint::GetEffectiveLook() const
{
	return Style ? Style->Look : Look;
}

void UPrismKeyHint::ApplyLook()
{
	PrismKeyChip::ApplyLook(GetEffectiveLook(), { Background, HoldFill, KeyText, KeyIcon });
	ApplyHoldProgress();
}

#undef LOCTEXT_NAMESPACE
