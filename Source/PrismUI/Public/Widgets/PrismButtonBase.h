#pragma once

#include "CoreMinimal.h"
#include "CommonButtonBase.h"
#include "Core/PrismBusyGate.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismButtonSounds.h"
#include "PrismButtonBase.generated.h"

class FActiveTimerHandle;
class UPrismTheme;
enum class EActiveTimerReturnType : uint8;

/**
 * The CommonUI button style Prism buttons use. It draws nothing: CommonUI needs a style class for the brushes of its
 * internal button, and without one that button paints a white box behind everything. Prism draws the button itself.
 */
UCLASS(NotBlueprintable, HideDropdown)
class PRISMUI_API UPrismCommonButtonStyle : public UCommonButtonStyle
{
	GENERATED_BODY()

public:
	UPrismCommonButtonStyle();
};

/**
 * What every clickable Prism control shares: it is a CommonUI button (input routing, focus, navigation, input
 * actions, selection, button groups, sounds), it works without a Blueprint by building its own widget tree, it turns
 * CommonUI's hover, press, focus, selection and enabled state into one set of Prism states, and it follows the theme.
 *
 * With CommonUI's Requires Hold it is clicked by holding it, for the theme's Duration.Hold (one second), or for the
 * times of a Hold Data class when one is set on the control or in the project's CommonUI input data. That time holds
 * for its input action too, whatever the action's own Hold trigger says: a control fills at one speed.
 *
 * Subclasses say what the control is made of (BuildDefaultWidgetTree), how it is styled (RefreshStyle) and what shows
 * its states (ApplyStates). Prism Button, Check Box, Switch and Radio Button are all this class underneath.
 */
UCLASS(Abstract)
class PRISMUI_API UPrismButtonBase : public UCommonButtonBase, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismButtonBase(const FObjectInitializer& ObjectInitializer);

	/**
	 * Starts (true) or ends (false) the work the control waits for. The Loading look (and a Prism Button's spinner or
	 * fill) appears after Loading Show Delay and stays at least Loading Min Show Time. While loading, clicks and the
	 * gamepad's accept are ignored unless Block Clicks While Loading is off; focus stays on the control.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetIsLoading(bool bInLoading);

	/** Whether the work is on: the last value given to Set Is Loading. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	bool IsLoading() const { return bLoading; }

	/** Whether the Loading look shows now: false during the delay, true for a moment after the work ends. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	bool IsLoadingShown() const { return LoadingGate.IsShown(); }

	/** Moves the loading delay and minimum time forward. The control's timer calls this; tests may call it directly. */
	void AdvanceLoadingTime(float DeltaTime);

	/** Sets a theme for this control and everything inside it. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/**
	 * Shows the look's Selected state without selecting the control: a tab bar does this for the tab around the selected
	 * sub-tab. A control that is selected shows it either way.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetLooksSelected(bool bInLooksSelected);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	bool LooksSelected() const { return bLooksSelected; }

	/** What the control plays from now on. A style that sets sounds still wins. */
	void SetSounds(const FPrismButtonSounds& InSounds) { Sounds = InSounds; }

	/**
	 * Plays the control's click sound (or the locked one), for code that acts for the player without a click: the tab bar
	 * does when a key moves it to the next tab.
	 */
	void PlayClickSound();

	/** The interaction states the control currently shows. */
	EPrismWidgetState GetStateFlags() const { return CurrentStates; }

	/**
	 * Whether the engine's Foreground Color reaches anything in this control. A control that builds its own tree knows
	 * what its content takes and answers for itself; any other control answers true. The Details panel hides Foreground
	 * Color when this is false.
	 */
	virtual bool UsesForegroundColor() const { return true; }

	/**
	 * Whether the control has CommonUI's input action icon (a Common Action Widget named InputActionWidget). Without
	 * one, the input action icon settings do nothing. A class default object answers from its Blueprint's widget tree.
	 */
	bool HasInputActionWidget() const;

	//~ UUserWidget
	virtual bool Initialize() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ UUserWidget
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	//~ UCommonButtonBase
	virtual void UpdateHoldData(ECommonInputType CurrentInputType) override;
	virtual bool NativeOnHoldProgress(float DeltaTime) override;
	virtual void NativeOnActionProgress(float HeldPercent) override;
	virtual void HoldReset() override;
	virtual void NativeOnCurrentTextStyleChanged() override;
	virtual void NativeOnPressed() override;
	virtual void NativeOnReleased() override;
	virtual void NativeOnHovered() override;
	virtual void NativeOnUnhovered() override;
	virtual void NativeOnClicked() override;
	virtual void HandleFocusReceived() override;
	virtual void HandleFocusLost() override;
	virtual void OnInputMethodChanged(ECommonInputType CurrentInputType) override;
	virtual void HandleButtonClicked() override;
	virtual FReply HandleButtonDoubleClicked() override;
	virtual void HandleTriggeringActionCommited() override;
	virtual void BindTriggeringInputActionToClick() override;
	virtual void UnbindTriggeringInputActionToClick() override;

	/**
	 * The key of the control's input action went down, is still down (told every frame while the screen can be reached)
	 * or was let go. ActionProgress is the progress of the action's own Hold trigger.
	 */
	void HandleActionHoldPressed();
	void HandleActionHoldProgress(float ActionProgress);
	void HandleActionHoldReleased();

	/** The input action ran: a press, or the end of its own Hold trigger's time. */
	void HandleActionExecuted();

	/** Moves the hold of an input action's key forward. Called with the time between two calls while it is down. */
	void AdvanceActionHold(float DeltaTime);

	/** Builds the widget tree of a control that has no Blueprint. WidgetTree exists and is empty when this is called. */
	virtual void BuildDefaultWidgetTree() PURE_VIRTUAL(UPrismButtonBase::BuildDefaultWidgetTree, );

	/** Pushes style, size and text to the widgets inside. Called when properties or the theme change. */
	virtual void RefreshStyle() {}

	/** Shows a set of states on the widgets inside. bAnimate is false while building or editing. */
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) {}

	/**
	 * Shows how much of a hold is done, 0..1: a hold of the control itself, or of the input action that triggers it. It
	 * is 0 again when the hold is let go, cancelled or done.
	 */
	virtual void ShowHoldProgress(float Progress) {}

	/** The sounds the control plays: its own, or those of a style that sets them. */
	virtual const FPrismButtonSounds& GetEffectiveSounds() const { return Sounds; }

	/** Works out the active states from CommonUI's and shows them. */
	void UpdateStates(bool bAnimate);

	/** Whether clicks are ignored while loading, so the work is not started twice. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Loading")
	bool bBlockClicksWhileLoading = true;

	/** Seconds of loading before it shows. Work that ends sooner never shows it, so quick work does not flash. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Loading", meta = (ClampMin = "0", UIMax = "2"))
	float LoadingShowDelay = 0.2f;

	/** Seconds loading stays shown once it has appeared, even if the work ends sooner, so it does not flicker. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Loading", meta = (ClampMin = "0", UIMax = "2"))
	float LoadingMinShowTime = 0.5f;

	/**
	 * What the control plays, as sound tokens of the theme. A sound asset set with CommonUI (a Sound Override above, or one
	 * in the Style class) plays instead of the token for the same event.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Prism|Sound", meta = (ShowOnlyInnerProperties))
	FPrismButtonSounds Sounds;

	/** A theme for this control and everything inside it. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", AdvancedDisplay)
	TObjectPtr<UPrismTheme> ThemeOverride;

#if WITH_EDITORONLY_DATA
	/** States to show in the designer, to check hover, press and the rest without running the game. Not used at runtime. */
	UPROPERTY(EditAnywhere, Category = "Prism", AdvancedDisplay, meta = (Bitmask, BitmaskEnum = "/Script/PrismUI.EPrismWidgetState"))
	int32 PreviewStates = 0;
#endif

private:
	EPrismWidgetState CurrentStates = EPrismWidgetState::None;
	bool bPressedState = false;
	bool bLooksSelected = false;
	/** Whether the focus look shows: focus from navigation, or from code while a gamepad is used (PrismFocusVisibility). */
	bool bFocusVisible = false;
	bool bLoading = false;

	/** Whether clicks are ignored now. */
	bool IsBlockingClicks() const { return bLoading && bBlockClicksWhileLoading; }

	void PlayHoverSound();

	/** What a click sounds like now, locked or not. None when CommonUI has a sound of its own for it. */
	FName GetClickSound() const;

	/** Whether CommonUI's click got through, in the click being handled. */
	bool bClickedNow = false;

	/** Takes the hold time from the theme again, for the input device in use. */
	void RefreshHoldTime();

	/** Lets the input action's hold keys go before CommonUI unbinds it, which would report an error otherwise. */
	void ForgetActionHoldKeys();

	/** The progress of a hold told last, so that ending one can be told too. */
	float LastHoldProgress = 0.f;
	bool bWarnedAboutTap = false;

	/** The input action's key is down and its hold counts. Over when it clicked, was let go or was cancelled. */
	bool bActionHolding = false;
	double LastActionHoldTime = 0.0;
	/** The action's own progress, to tell the end of its Hold trigger from a press. */
	float LastActionProgress = 0.f;

	/** Runs the loading timer while the gate waits for its delay or minimum time. */
	void UpdateLoadingTimer();
	EActiveTimerReturnType HandleLoadingTimer(double CurrentTime, float DeltaTime);

	FPrismBusyGate LoadingGate;
	/** The control's own loading clock: it moves only while the timer runs, which is all the gate needs. */
	double LoadingClock = 0.0;
	TWeakPtr<FActiveTimerHandle> LoadingTimer;

	FPrismThemeBinding ThemeBinding;
};
