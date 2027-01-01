#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "Containers/Ticker.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismNamedStyle.h"
#include "PrismDialog.generated.h"

class APlayerController;
class FActiveTimerHandle;
class SWidget;
class UCommonActivatableWidgetContainerBase;
class UPanelWidget;
class UPrismButton;
class UPrismRichText;
class UPrismShape;
class UPrismText;

/** One button of a Prism Dialog. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismDialogButton
{
	GENERATED_BODY()

	/** What the dialog returns when this button is chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FName Id;

	/** In a dialog with a countdown, "{Seconds}" shows the seconds left: "Revert ({Seconds})". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FText Label;

	/** The Prism Button design: Primary for the main answer, Danger for one that destroys or loses something. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	EPrismButtonVariant Variant = EPrismButtonVariant::Secondary;

	/** A button style the theme has by this name, in place of the Variant's look. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetButtonStyleOptions"))
	FName VariantName;

	/** Back (the gamepad's B / circle, or Escape) chooses this button. Without one, Back does nothing in the dialog. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	bool bCancel = false;

	/** Focus starts here. Without one, it starts on the first Primary button, or else on the first button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	bool bFocused = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismDialogResultEvent, FName, ButtonId);

/**
 * A dialog: a title, a body in rich text (theme tags work) and a row of buttons over a darkened screen. A CommonUI
 * screen: while it is open, input goes to it alone, focus cannot leave it and the screen behind takes no clicks.
 * Choosing a button reports its Id (On Result) and closes the dialog.
 *
 * Open one with the Show Prism Dialog node, on the viewport or on a CommonUI stack. As it is, it builds a ready
 * layout. For a design of your own make a Blueprint from it: name a Prism Text "TitleText", a Prism Rich Text
 * "BodyText" and a panel (a Wrap, Horizontal or Vertical Box) "ButtonPanel" to have them filled in; each is optional. Name
 * the widget that frames them "Panel" and it grows into place as the dialog opens. As on a Prism Button, the look
 * (Style or Look) drives the parts it knows by name: a Prism Shape "Backdrop", a Prism Shape "Panel", the texts'
 * typography and, in a Vertical Box, the spacing; rename a part to design it by hand. A new Blueprint starts with
 * the ready layout.
 */
UCLASS(meta = (DisplayName = "Prism Dialog"))
class PRISMUI_API UPrismDialog : public UCommonActivatableWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismDialog(const FObjectInitializer& ObjectInitializer);

	/**
	 * Opens a dialog. With a Stack it is added to that CommonUI stack (or queue), which then owns it; otherwise it goes
	 * on the viewport above everything else, a later dialog above an earlier one, and is removed when it closes.
	 * An empty Dialog Class uses Prism Dialog itself; no Owning Player uses the first local player.
	 *
	 * With Timeout Seconds above 0 the dialog counts down from when it is first on screen, in real time, and then
	 * chooses Timeout Button Id by itself (empty: the Cancel button). Only an answer ends the countdown early.
	 * "{Seconds}" in the body and in the buttons' labels is the seconds left.
	 */
	static UPrismDialog* Show(UObject* WorldContextObject, const FText& Title, const FText& Body, const TArray<FPrismDialogButton>& Buttons,
		TSubclassOf<UPrismDialog> DialogClass = nullptr, UCommonActivatableWidgetContainerBase* Stack = nullptr, APlayerController* OwningPlayer = nullptr,
		float TimeoutSeconds = 0.f, FName TimeoutButtonId = NAME_None);

	/** Sets what the dialog says and offers. The buttons are made anew. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog")
	void SetContent(const FText& InTitle, const FText& InBody, const TArray<FPrismDialogButton>& InButtons);

	/** Chooses a button as a click would: reports it and closes the dialog. Only the dialog's own buttons count, once. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog")
	void Choose(FName ButtonId);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	FText GetTitle() const { return Title; }

	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	FText GetBody() const { return Body; }

	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	const TArray<FPrismDialogButton>& GetButtons() const { return Buttons; }

	/** The button made for an Id, or null. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	UPrismButton* GetButton(FName ButtonId) const;

	/** The Id Back chooses, or None when no button is marked Cancel. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	FName GetCancelButtonId() const;

	/** The Id focus starts on, or None without buttons. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	FName GetFocusedButtonId() const;

	/** True once a button was chosen: the dialog is closing or closed. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	bool IsResultChosen() const { return bResultChosen; }

	/** Uses a style asset for the dialog's design. Null returns to the Style Name, else the theme's default style, else the Look below. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog")
	void SetStyle(UPrismDialogStyle* InStyle);

	/** Uses a style the theme has by this name. None returns to the Look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog")
	void SetStyleName(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetDialogStyleOptions")) FName InName);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Dialog")
	void SetLook(const FPrismDialogLook& InLook);

	/** The look in use: the style asset's, or the widget's own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	const FPrismDialogLook& GetEffectiveLook() const;

	/** True from the moment a dialog on the viewport closes until its fade out ends and it is removed. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Dialog")
	bool IsClosing() const { return bClosing; }

	/** How far the dialog is shown: 0 hidden, 1 fully open. Moves with the Look's Transition. */
	float GetMotionProgress() const { return MotionProgress; }

	/** Moves the open or close motion on by DeltaSeconds; the motion's timer calls it every frame. Returns true when done. */
	bool AdvanceMotion(float DeltaSeconds);

	UPrismText* GetTitleText() const { return TitleText; }
	UPrismRichText* GetBodyText() const { return BodyText; }
	UPanelWidget* GetButtonPanel() const { return ButtonPanel; }
	UWidget* GetPanel() const { return Panel; }
	UPrismShape* GetBackdrop() const { return Backdrop; }

	/** Reports the chosen button's Id, just before the dialog closes. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Dialog")
	FPrismDialogResultEvent OnResult;

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

	//~ UCommonActivatableWidget
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	/** Back chooses the Cancel button; without one the dialog keeps Back, so the screen behind does not react. */
	virtual bool NativeOnHandleBackAction() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void OnWidgetRebuilt() override;

	//~ UUserWidget
	virtual void NativeConstruct() override;
	/**
	 * Back keys (B / circle, Escape) reaching the dialog through its focused button. CommonUI's own Back action only
	 * works when the project sets CommonUI input data with a back action; this works without it, and the two never
	 * both run: a key CommonUI takes as its action does not reach Slate.
	 */
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	//~ UCommonActivatableWidget
	virtual UWidget* NativeGetDesiredFocusTarget() const override;
	virtual void NativeOnActivated() override;
	virtual void NativeOnDeactivated() override;

	/** Builds the layout of a dialog that has no Blueprint. */
	void BuildDefaultWidgetTree();

	/** Fills the bound widgets from the content: texts, and a button for each entry. */
	void ApplyContent();

	/**
	 * Hands focus back to the widget that had it before the dialog opened, if it is still there. Under another dialog
	 * (Above) it leaves focus alone and lets that one hand it back.
	 */
	void RestorePreviousFocus(UPrismDialog* Above);

	/** Applies the look to the parts it knows by name, built by the class or in a Blueprint, and to the buttons' spacing. */
	void ApplyLook();

	/** Starts fading in (or out), from where the motion is now. Without Slate yet, it starts when Slate is built. */
	void StartMotion(bool bOpen);
	void ApplyMotionProgress();
	EActiveTimerReturnType HandleMotionTimer(double CurrentTime, float DeltaTime);
	void FinishClosing();

	/** The dialog's design as an asset. When set, it replaces the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismDialogStyle> Style;

	/**
	 * A style the theme has by this name (its Styles list), so another theme can give the dialog another design. None, or a
	 * name the theme does not have: the theme's Dialog.Default while the Look below is unchanged, or else the Look. Not used
	 * while a Style is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetDialogStyleOptions"))
	FName StyleName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr"))
	FPrismDialogLook Look;

	/** The widget that frames the content; the motion scales it, and the look styles it when it is a Prism Shape. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Panel;

	/** The screen-filling shape behind the panel: it darkens the screen and takes the clicks meant for it. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> Backdrop;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> TitleText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismRichText> BodyText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> ButtonPanel;

private:
	/** The theme's style for the Style Name. */
	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	FText Title;
	FText Body;
	TArray<FPrismDialogButton> Buttons;

	/** The buttons made for the entries of Buttons, in the same order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrismButton>> ButtonWidgets;

	/** Makes the dialog ready for a new question: not answered, not opened yet, with no focus to hand back. */
	void ForgetLastQuestion();

	/** Gives the dialog its countdown, after its content; 0 seconds for none. It starts when the dialog first opens. */
	void SetTimeout(float Seconds, FName ButtonId);

	/** The button a countdown chooses: Timeout Button Id's, or else the Cancel button; null without either. */
	const FPrismDialogButton* FindTimeoutButton() const;

	void StartCountdown();
	void StopCountdown();

	/** Moves the countdown on to a time of the platform clock. Returns false once it has ended. */
	bool UpdateCountdown(double Now);

	/** Text with the seconds left in place of "{Seconds}"; as it is without a countdown. */
	FText WithSeconds(const FText& Text) const;

	/** Shows the seconds left in the texts that have them. The buttons stay, and so does focus. */
	void RefreshSeconds();

	/** Shows Back in an action bar under the Cancel button's label, or hides it without a Cancel button. */
	void RefreshBackAction();

	FPrismThemeBinding ThemeBinding;

	float TimeoutSeconds = 0.f;
	FName TimeoutButtonId;

	/** When the countdown ends, on the platform clock (FPlatformTime::Seconds). */
	double CountdownEnd = 0.0;
	int32 SecondsLeft = 0;

	/** The body's own minimum width, while a countdown holds it wider. */
	TOptional<float> BodyMinWidth;
	FTSTicker::FDelegateHandle CountdownTicker;

	/** CommonUI's Back action of this dialog, once it is constructed. */
	FUIActionBindingHandle BackAction;

	/** The stack Show added the dialog to, if any. */
	TWeakObjectPtr<UCommonActivatableWidgetContainerBase> OwningStack;

	/** Set by Show for a dialog it put on the viewport: it fades out and removes itself when it closes. */
	bool bRemoveWhenClosed = false;
	bool bClosing = false;
	bool bOpened = false;
	bool bMotionPending = false;
	bool bMotionOpening = true;
	float MotionProgress = 1.f;
	float MotionStartProgress = 0.f;
	float MotionElapsed = 0.f;
	TWeakPtr<FActiveTimerHandle> MotionTimer;
	FPrismResolvedTransition ResolvedTransition;

	friend struct FPrismDialogTestAccess;
	bool bResultChosen = false;
	bool bPreviousFocusTaken = false;

	/** What had focus when the dialog opened, held weakly: it may be gone by the time the dialog closes. */
	TWeakPtr<SWidget> PreviousFocus;
};
