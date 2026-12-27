#include "Widgets/PrismButtonBase.h"

#include "CommonActionWidget.h"
#include "CommonInputSubsystem.h"
#include "Core/PrismFocusVisibility.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/UIActionBinding.h"
#include "InputAction.h"
#include "PrismUIModule.h"
#include "Widgets/PrismNativeTree.h"

#define LOCTEXT_NAMESPACE "PrismUI"

namespace PrismButtonBasePrivate
{
	/** The name CommonUI binds its input action icon by (UCommonButtonBase::InputActionWidget). */
	const FName InputActionWidgetName(TEXT("InputActionWidget"));

	/** The hold time without a Hold Data class: the theme's token, or this many seconds when it has none. */
	const FName HoldTimeToken(TEXT("Duration.Hold"));
	constexpr float FallbackHoldTime = 1.f;

	/** With a hold time of 0 CommonUI never runs the hold, so the control could not be clicked at all. */
	constexpr float MinHoldTime = 0.01f;

	/** Whether CommonUI has a sound of its own to play: any of these is set. */
	bool HasAnySound(std::initializer_list<const FSlateSound*> Sounds)
	{
		for (const FSlateSound* Sound : Sounds)
		{
			if (Sound->GetResourceObject())
			{
				return true;
			}
		}
		return false;
	}

	/** One frame adds no more than this to a hold: a tap that lands after a hitch must not count as a long hold. */
	constexpr float MaxHoldStep = 0.1f;
}

UPrismCommonButtonStyle::UPrismCommonButtonStyle()
{
	for (FSlateBrush* Brush : { &NormalBase, &NormalHovered, &NormalPressed, &SelectedBase, &SelectedHovered, &SelectedPressed, &Disabled })
	{
		Brush->DrawAs = ESlateBrushDrawType::NoDrawType;
	}
}

UPrismButtonBase::UPrismButtonBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Style = UPrismCommonButtonStyle::StaticClass();
	// The Disabled state of the look says what a disabled control looks like; CommonUI's blanket half alpha on top
	// of it would dim the control twice.
	bApplyAlphaOnDisable = false;
}

bool UPrismButtonBase::Initialize()
{
	// A control without a Blueprint has no widget tree, so it makes its own.
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

bool UPrismButtonBase::HasInputActionWidget() const
{
	if (InputActionWidget)
	{
		return true;
	}
	// A class default object (or a widget not yet initialized) has no bound widgets: its Blueprint's tree says.
	const UWidgetBlueprintGeneratedClass* BlueprintClass = Cast<UWidgetBlueprintGeneratedClass>(GetClass());
	const UWidgetBlueprintGeneratedClass* TreeOwner = BlueprintClass ? BlueprintClass->FindWidgetTreeOwningClass() : nullptr;
	const UWidgetTree* Tree = TreeOwner ? TreeOwner->GetWidgetTreeArchetype() : nullptr;
	return Tree && Cast<UCommonActionWidget>(Tree->FindWidget(PrismButtonBasePrivate::InputActionWidgetName)) != nullptr;
}

TSharedRef<SWidget> UPrismButtonBase::RebuildWidget()
{
	TSharedRef<SWidget> Widget = Super::RebuildWidget();
	ThemeBinding.Bind(this);
	return Widget;
}

void UPrismButtonBase::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

void UPrismButtonBase::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	RefreshStyle();
	RefreshHoldTime();
	UpdateStates(/*bAnimate*/ false);
	// Loading set before the widget existed waits for its delay now that there is a widget to time it.
	UpdateLoadingTimer();
}

void UPrismButtonBase::SetLooksSelected(bool bInLooksSelected)
{
	if (bLooksSelected != bInLooksSelected)
	{
		bLooksSelected = bInLooksSelected;
		UpdateStates(/*bAnimate*/ true);
	}
}

void UPrismButtonBase::UpdateStates(bool bAnimate)
{
	EPrismWidgetState NewStates = EPrismWidgetState::None;

#if WITH_EDITORONLY_DATA
	if (IsDesignTime())
	{
		NewStates = static_cast<EPrismWidgetState>(PreviewStates);
	}
	else
#endif
	{
		// IsInteractionEnabled is also false for a hidden control, which says nothing about how it should look.
		const ESlateVisibility CurrentVisibility = GetVisibility();
		const bool bShown = CurrentVisibility != ESlateVisibility::Collapsed && CurrentVisibility != ESlateVisibility::Hidden;
		const bool bDisabled = !GetIsEnabled() || (bShown && !IsInteractionEnabled());

		if (bDisabled)
		{
			EnumAddFlags(NewStates, EPrismWidgetState::Disabled);
		}
		else
		{
			if (IsHovered())
			{
				EnumAddFlags(NewStates, EPrismWidgetState::Hovered);
			}
			if (bPressedState)
			{
				EnumAddFlags(NewStates, EPrismWidgetState::Pressed);
			}
		}
		if (bFocusVisible)
		{
			EnumAddFlags(NewStates, EPrismWidgetState::Focused);
		}
		if (GetSelected() || bLooksSelected)
		{
			EnumAddFlags(NewStates, EPrismWidgetState::Selected);
		}
		if (LoadingGate.IsShown())
		{
			EnumAddFlags(NewStates, EPrismWidgetState::Loading);
		}
	}

	CurrentStates = NewStates;
	ApplyStates(NewStates, bAnimate);
}

void UPrismButtonBase::NativeOnCurrentTextStyleChanged()
{
	// CommonUI calls this whenever hover, selection or enabled state changes: the one hook that covers them all.
	Super::NativeOnCurrentTextStyleChanged();
	UpdateStates(/*bAnimate*/ true);
}

void UPrismButtonBase::NativeOnPressed()
{
	bPressedState = true;
	Super::NativeOnPressed();
	UpdateStates(/*bAnimate*/ true);
}

void UPrismButtonBase::NativeOnReleased()
{
	bPressedState = false;
	Super::NativeOnReleased();
	UpdateStates(/*bAnimate*/ true);
}

void UPrismButtonBase::NativeOnHovered()
{
	Super::NativeOnHovered();
	// A finger has no hover; CommonUI makes one up for every press. With a gamepad CommonUI moves the cursor to what has
	// focus: whether that is heard was decided when focus came.
	const UCommonInputSubsystem* InputSubsystem = GetInputSubsystem();
	const ECommonInputType InputType = InputSubsystem ? InputSubsystem->GetCurrentInputType() : ECommonInputType::MouseAndKeyboard;
	const bool bCursorFollowedFocus = InputType == ECommonInputType::Gamepad && PrismFocusVisibility::FindCause(GetCachedWidget()).IsSet();
	if (InputType != ECommonInputType::Touch && !bCursorFollowedFocus)
	{
		PlayHoverSound();
	}
}

void UPrismButtonBase::PlayHoverSound()
{
	const UCommonButtonStyle* CommonStyle = GetStyleCDO();
	const bool bCommonUIPlays = PrismButtonBasePrivate::HasAnySound({ &HoveredSlateSoundOverride, &CommonStyle->HoveredSlateSound })
		|| (GetSelected() && PrismButtonBasePrivate::HasAnySound({ &SelectedHoveredSlateSoundOverride, &CommonStyle->SelectedHoveredSlateSound.Sound }));
	if (IsInteractionEnabled() && !bCommonUIPlays)
	{
		PrismSounds::PlayHover(*this, GetEffectiveSounds().Hover);
	}
}

FName UPrismButtonBase::GetClickSound() const
{
	using namespace PrismButtonBasePrivate;
	const UCommonButtonStyle* CommonStyle = GetStyleCDO();
	if (GetLocked())
	{
		const bool bCommonUIPlays = HasAnySound({ &LockedClickedSlateSoundOverride, &LockedPressedSlateSoundOverride,
			&CommonStyle->LockedClickedSlateSound.Sound, &CommonStyle->LockedPressedSlateSound.Sound });
		return bCommonUIPlays ? FName() : GetEffectiveSounds().Locked;
	}
	const bool bCommonUIPlays = HasAnySound({ &ClickedSlateSoundOverride, &PressedSlateSoundOverride, &CommonStyle->ClickedSlateSound, &CommonStyle->PressedSlateSound })
		|| (GetSelected() && HasAnySound({ &SelectedClickedSlateSoundOverride, &SelectedPressedSlateSoundOverride,
			&CommonStyle->SelectedClickedSlateSound.Sound, &CommonStyle->SelectedPressedSlateSound.Sound }));
	return bCommonUIPlays ? FName() : GetEffectiveSounds().Click;
}

void UPrismButtonBase::PlayClickSound()
{
	PrismSounds::Play(*this, GetClickSound());
}

void UPrismButtonBase::NativeOnUnhovered()
{
	Super::NativeOnUnhovered();
	// A click let go beside the control does nothing, and CommonUI ends a finger's hold that slides off. A mouse button's
	// hold it would run to the end, wherever the pointer went. A key's hold does not depend on the pointer.
	if (bPressedState && FSlateApplication::Get().GetPressedMouseButtons().Contains(EKeys::LeftMouseButton))
	{
		HoldReset();
	}
}

void UPrismButtonBase::HandleFocusReceived()
{
	// A click focuses the control too, and by then it is already pressed: that focus is never shown. Otherwise the
	// cause decides; CommonUI focuses a screen's first control when it opens, which a mouse user should not see.
	const EFocusCause Cause = PrismFocusVisibility::FindCause(GetCachedWidget()).Get(EFocusCause::SetDirectly);
	bFocusVisible = !bPressedState && PrismFocusVisibility::ShouldShow(Cause, GetOwningLocalPlayer());
	Super::HandleFocusReceived();
	// Moving with keys sounds like moving with the pointer. Focus given by code is no move of the player's.
	if (Cause == EFocusCause::Navigation)
	{
		PlayHoverSound();
	}
	UpdateStates(/*bAnimate*/ true);
}

void UPrismButtonBase::OnInputMethodChanged(ECommonInputType CurrentInputType)
{
	Super::OnInputMethodChanged(CurrentInputType);
	// A player who picks up the gamepad needs to see where focus already is, before the first press moves it.
	if (CurrentInputType == ECommonInputType::Gamepad && !bFocusVisible && PrismFocusVisibility::FindCause(GetCachedWidget()).IsSet())
	{
		bFocusVisible = true;
		UpdateStates(/*bAnimate*/ true);
	}
}

void UPrismButtonBase::HandleFocusLost()
{
	bFocusVisible = false;
	Super::HandleFocusLost();
	UpdateStates(/*bAnimate*/ true);
}

void UPrismButtonBase::HandleThemeChanged()
{
	RefreshStyle();
	RefreshHoldTime();
}

void UPrismButtonBase::NativeDestruct()
{
	ForgetActionHoldKeys();
	Super::NativeDestruct();
	// A hold clicks while the key or the mouse button is still down, so a control that closes its own screen never hears
	// it go up. Without this it would look pressed, and part held, when the screen opens again.
	bPressedState = false;
	bActionHolding = false;
	HoldReset();
}

FReply UPrismButtonBase::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// A press starts with a key going down here. A key that is still down from before (a hold that opened this screen)
	// only repeats, and must not press what has focus now.
	if (InKeyEvent.IsRepeat() && !bPressedState && FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept)
	{
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UPrismButtonBase::RefreshHoldTime()
{
	const UCommonInputSubsystem* InputSubsystem = GetInputSubsystem();
	UpdateHoldData(InputSubsystem ? InputSubsystem->GetCurrentInputType() : ECommonInputType::MouseAndKeyboard);
}

void UPrismButtonBase::UpdateHoldData(ECommonInputType CurrentInputType)
{
	using namespace PrismButtonBasePrivate;
	Super::UpdateHoldData(CurrentInputType);
	if (!HoldData)
	{
		HoldTime = FPrismScalar(HoldTimeToken, FallbackHoldTime).Resolve(FPrismThemeRegistry::ResolveTheme(this));
		// CommonUI's own way back jumps when it is shorter than the hold. The hold ends at once; what shows it goes back.
		HoldRollbackTime = 0.f;
	}
	HoldTime = FMath::Max(HoldTime, MinHoldTime);
}

bool UPrismButtonBase::NativeOnHoldProgress(float DeltaTime)
{
	// Disabled, hidden or busy since the hold started: CommonUI would run it to the end and then ignore the click.
	if (!IsInteractionEnabled() || IsBlockingClicks())
	{
		HoldReset();
		return false;
	}
	return Super::NativeOnHoldProgress(FMath::Min(DeltaTime, PrismButtonBasePrivate::MaxHoldStep));
}

void UPrismButtonBase::NativeOnActionProgress(float HeldPercent)
{
	LastHoldProgress = HeldPercent;
	Super::NativeOnActionProgress(HeldPercent);
	ShowHoldProgress(IsBlockingClicks() ? 0.f : HeldPercent);
}

void UPrismButtonBase::HoldReset()
{
	Super::HoldReset();
	// CommonUI drops the progress without telling anyone, so whatever shows it would stay part full.
	if (LastHoldProgress > 0.f)
	{
		NativeOnActionProgress(0.f);
	}
}

void UPrismButtonBase::SetIsLoading(bool bInLoading)
{
	if (bLoading == bInLoading)
	{
		return;
	}
	bLoading = bInLoading;
	LoadingGate.ShowDelay = LoadingShowDelay;
	LoadingGate.MinShowTime = LoadingMinShowTime;
	if (LoadingGate.SetBusy(bLoading, LoadingClock))
	{
		UpdateStates(/*bAnimate*/ true);
	}
	UpdateLoadingTimer();
}

void UPrismButtonBase::AdvanceLoadingTime(float DeltaTime)
{
	LoadingClock += FMath::Max(DeltaTime, 0.f);
	if (LoadingGate.Update(LoadingClock))
	{
		UpdateStates(/*bAnimate*/ true);
	}
}

void UPrismButtonBase::UpdateLoadingTimer()
{
	const TSharedPtr<SWidget> Widget = GetCachedWidget();
	if (LoadingGate.NeedsUpdates() && !LoadingTimer.IsValid() && Widget.IsValid())
	{
		LoadingTimer = Widget->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double CurrentTime, float DeltaTime)
		{
			return HandleLoadingTimer(CurrentTime, DeltaTime);
		}));
	}
}

EActiveTimerReturnType UPrismButtonBase::HandleLoadingTimer(double CurrentTime, float DeltaTime)
{
	AdvanceLoadingTime(DeltaTime);
	if (LoadingGate.NeedsUpdates())
	{
		return EActiveTimerReturnType::Continue;
	}
	LoadingTimer.Reset();
	return EActiveTimerReturnType::Stop;
}

void UPrismButtonBase::HandleButtonClicked()
{
	// Ignored, not disabled: a disabled control would lose focus and look disabled while it is only busy.
	if (IsBlockingClicks())
	{
		return;
	}
	// The sound comes from here and not from CommonUI's click sound: that one plays for a tap on a control that wants a
	// hold and for a click that is ignored, and is missing when a hold or an input action clicks. It comes after the
	// listeners, so a click that opened something is heard as that.
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	const FName ClickSound = GetClickSound();
	bClickedNow = false;
	Super::HandleButtonClicked();
	if (bClickedNow && PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, ClickSound);
	}
}

void UPrismButtonBase::NativeOnClicked()
{
	bClickedNow = true;
	Super::NativeOnClicked();
}

FReply UPrismButtonBase::HandleButtonDoubleClicked()
{
	return IsBlockingClicks() ? FReply::Handled() : Super::HandleButtonDoubleClicked();
}

void UPrismButtonBase::HandleTriggeringActionCommited()
{
	// A hold of the control itself runs on a ticker; an input action's only tells its progress.
	const bool bEndsActionHold = LastHoldProgress >= 1.f && !HoldTickerHandle.IsValid();
	// The input action path plays the press sound and fires its event before it clicks. A busy control does neither, and
	// so does a click that CommonUI would drop: an action without a Hold trigger runs as soon as its key goes down.
	const bool bIsTap = bRequiresHold && CurrentHoldProgress < 1.f;
	if (!IsBlockingClicks())
	{
		if (!bIsTap)
		{
			Super::HandleTriggeringActionCommited();
		}
		else if (!bWarnedAboutTap)
		{
			bWarnedAboutTap = true;
			UE_LOG(LogPrismUI, Warning, TEXT("[Button] InputActionIgnored Button=%s Reason=Requires Hold is on, but its input action was not held. Give the action a Hold trigger with a Hold Time Threshold above 0."), *GetPathName());
		}
	}
	// CommonUI presses the control when an action's hold starts, but releases it only when the key is let go early.
	if (bEndsActionHold && bPressedState)
	{
		NativeOnReleased();
	}
}

void UPrismButtonBase::BindTriggeringInputActionToClick()
{
	Super::BindTriggeringInputActionToClick();
	// CommonUI binds its own functions, which take the time and the click from the action's Hold trigger. The control
	// has a hold time of its own, so it only wants to know when the key is down.
	if (const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(TriggeringBindingHandle))
	{
		Binding->OnHoldActionPressed.RemoveAll(this);
		Binding->OnHoldActionProgressed.RemoveAll(this);
		Binding->OnHoldActionReleased.RemoveAll(this);
		Binding->OnHoldActionPressed.AddUObject(this, &UPrismButtonBase::HandleActionHoldPressed);
		Binding->OnHoldActionProgressed.AddUObject(this, &UPrismButtonBase::HandleActionHoldProgress);
		Binding->OnHoldActionReleased.AddUObject(this, &UPrismButtonBase::HandleActionHoldReleased);
		Binding->OnExecuteAction.BindUObject(this, &UPrismButtonBase::HandleActionExecuted);
	}
}

void UPrismButtonBase::HandleActionHoldPressed()
{
	if (bRequiresHold)
	{
		// A Hold Data class can have the last hold still going back: this one goes on from there, as the mouse's does.
		if (HoldProgressRollbackTickerHandle.IsValid())
		{
			FTSTicker::RemoveTicker(HoldProgressRollbackTickerHandle);
			HoldProgressRollbackTickerHandle = nullptr;
		}
		bActionHolding = true;
		LastActionHoldTime = FPlatformTime::Seconds();
	}
	NativeOnPressed();
}

void UPrismButtonBase::HandleActionHoldProgress(float ActionProgress)
{
	LastActionProgress = ActionProgress;
	if (!bRequiresHold)
	{
		NativeOnActionProgress(ActionProgress);
		return;
	}
	const double Now = FPlatformTime::Seconds();
	const float DeltaTime = static_cast<float>(Now - LastActionHoldTime);
	LastActionHoldTime = Now;
	AdvanceActionHold(DeltaTime);
}

void UPrismButtonBase::AdvanceActionHold(float DeltaTime)
{
	// The ticker runs while the mouse holds the control as well. One of the two counts, or it would fill twice as fast.
	if (bActionHolding && !HoldTickerHandle.IsValid())
	{
		bActionHolding = NativeOnHoldProgress(DeltaTime);
	}
}

void UPrismButtonBase::HandleActionHoldReleased()
{
	bActionHolding = false;
	if (!bRequiresHold)
	{
		NativeOnReleased();
	}
	else if (bPressedState)
	{
		// Not after a hold that clicked: that one was released then.
		HandleButtonReleased();
	}
}

void UPrismButtonBase::HandleActionExecuted()
{
	if (!bRequiresHold || LastActionProgress < 1.f)
	{
		HandleTriggeringActionCommited();
		return;
	}
	// The Hold trigger's time is up, which means nothing here. CommonUI ended the hold before it told, and would not tell
	// when the key is let go; started again, it does.
	const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(TriggeringBindingHandle);
	if (bPressedState && Binding.IsValid())
	{
		Binding->BeginHold();
	}
}

void UPrismButtonBase::UnbindTriggeringInputActionToClick()
{
	bActionHolding = false;
	ForgetActionHoldKeys();
	Super::UnbindTriggeringInputActionToClick();
}

void UPrismButtonBase::ForgetActionHoldKeys()
{
	// CommonUI (5.8) counts an action's hold keys when it is bound, but looks up those of an Enhanced Input action only
	// when a key goes down. Unbound after that, on a screen that stays, the count drops below zero and CommonUI reports
	// it (HoldBindingsCount >= 0). Without the keys the action leaves as it was counted.
	const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(TriggeringBindingHandle);
	if (Binding.IsValid() && Binding->InputAction.IsValid())
	{
		// Reset keeps the memory: a hold that removes its own control is called from a loop over these keys.
		Binding->HoldMappings.Reset();
	}
}

void UPrismButtonBase::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		// The widgets inside resolve against the override too, so tell them all.
		FPrismThemeRegistry::BroadcastThemeChanged(this);
	}
}

#if WITH_EDITOR
const FText UPrismButtonBase::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
