#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Styles/PrismNamedStyle.h"
#include "Widgets/PrismButtonBase.h"
#include "PrismButton.generated.h"

class UHorizontalBox;
class UOverlay;
class UPrismButtonStyle;
class UPrismIcon;
class UPrismLoadingFill;
class UPrismSpinner;
class UPrismSpinnerStyle;
class UPrismStateShape;
class UPrismText;
struct FPrismInteractiveLook;

/**
 * A button drawn by Prism and driven by CommonUI.
 *
 * Everything CommonUI gives a button still applies: input routing, focus and navigation with keyboard and gamepad,
 * triggering input actions, hold-to-confirm, selection and button groups, click sounds. Prism adds the look: a
 * background with fills, strokes and shadows per state, animated between states, taken from the theme.
 *
 * Use it as it is (drop it in the designer, pick a Variant and a Size, type a label), or make a Blueprint from it and
 * lay out your own content. In a Blueprint, name a Prism State Shape "Background" and a Prism Text "Label" and the
 * button drives them; both are optional. A Prism Icon named "LeadingIcon" and one named "TrailingIcon" show the button's
 * icons. For loading, a Prism Spinner named "Spinner" and a Prism Loading Fill named "LoadingFill" are driven too.
 *
 * With Requires Hold the button is clicked by holding it. The same fill shows how much of the hold is done and goes back
 * when it is let go early.
 */
UCLASS(meta = (DisplayName = "Prism Button"))
class PRISMUI_API UPrismButton : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	UPrismButton(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetLabelText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	FText GetLabelText() const { return LabelText; }

	/** Shows an icon of the theme before the label. None shows none. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetLeadingIconName(FName InIcon);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	FName GetLeadingIconName() const { return LeadingIconName; }

	/** Shows an icon of the theme after the label. None shows none. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetTrailingIconName(FName InIcon);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	FName GetTrailingIconName() const { return TrailingIconName; }

	/** Uses a style asset for the button's design. Null returns to the Variant Name, or else the theme's style for the Variant. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetPrismStyle(UPrismButtonStyle* InStyle);

	/** Uses a style the theme has by this name. None returns to the theme's style for the Variant, or else the Variant's built-in look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetVariantName(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetButtonStyleOptions")) FName InName);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetVariant(EPrismButtonVariant InVariant);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetControlSize(EPrismControlSize InSize);

	/** Where the icons and the label stand when the button is wider than they are. A style can set it itself. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetContentAlignment(EPrismContentAlignment InAlignment);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetBusyMode(EPrismButtonBusyMode InMode);

	/** How much of the work is done, 0..1: the fill of Busy Mode Fill. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Button")
	void SetLoadingProgress(float InProgress);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Button")
	float GetLoadingProgress() const { return LoadingProgress; }

	/** How far the fill of a hold stands, 0..1. It follows the hold, and goes back over a moment when it is let go. */
	float GetShownHold() const { return ShownHold; }

	/** Moves the fill's way back forward. The button's timer calls this; tests may call it directly. */
	void AdvanceHoldRewind(float DeltaTime);

	UPrismStateShape* GetBackground() const { return Background; }
	UPrismText* GetLabel() const { return Label; }
	UPrismIcon* GetLeadingIcon() const { return LeadingIcon; }
	UPrismIcon* GetTrailingIcon() const { return TrailingIcon; }
	UPrismSpinner* GetSpinner() const { return Spinner; }
	UPrismLoadingFill* GetLoadingFill() const { return LoadingFill; }

	//~ UPrismButtonBase
	virtual bool UsesForegroundColor() const override;

#if WITH_EDITOR
	//~ UObject
	virtual bool CanEditChange(const FProperty* InProperty) const override;
#endif

protected:
	//~ UUserWidget
	virtual void NativeDestruct() override;

	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void RefreshStyle() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;
	virtual void ShowHoldProgress(float Progress) override;
	virtual const FPrismButtonSounds& GetEffectiveSounds() const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	FText LabelText;

	/**
	 * An icon of the theme (its Icons list) before the label, in the label's colour in every state. For a button with
	 * only an icon, clear the Label Text.
	 * The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName LeadingIconName;

	/** An icon of the theme after the label. The names come from the same theme as Leading Icon Name's. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName TrailingIconName;

	/** The button's design as an asset. When set, it replaces the Variant below, and the Size unless its Set Size is off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismButtonStyle> PrismStyle;

	/**
	 * A look the theme has by this name (its Styles list), so another theme can give the button another shape. None, or a
	 * name the theme does not have: the style the theme has for the Variant below (Button.Primary, Button.Ghost...), or else
	 * the Variant's built-in look.
	 * The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "PrismStyle == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetButtonStyleOptions"))
	FName VariantName;

	/** A ready-made look, built from the theme's colours. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "PrismStyle == nullptr"))
	EPrismButtonVariant Variant = EPrismButtonVariant::Primary;

	/** Height, padding, label size and icon size (the theme's Control.Height.* and Icon.* tokens). A style can set them itself. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	EPrismControlSize ControlSize = EPrismControlSize::Medium;

	/**
	 * Where the icons and the label stand when the button is wider than they are: left for the entries of a vertical menu.
	 * A style can set it itself. A Blueprint of the button lays its content out itself.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	EPrismContentAlignment ContentAlignment = EPrismContentAlignment::Center;

	/** The shape drawn behind the content. Created by the button itself when it has no Blueprint. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> Label;

	/** Shows Leading Icon Name, and nothing while there is none. Created by the button when it has no Blueprint. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIcon> LeadingIcon;

	/** Shows Trailing Icon Name, and nothing while there is none. Created by the button when it has no Blueprint. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIcon> TrailingIcon;

	/** What shows while loading, besides the look's Loading state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Loading")
	EPrismButtonBusyMode BusyMode = EPrismButtonBusyMode::Replace;

	/**
	 * The loading spinner's design. Empty: a ring in the label's colour for Replace, small dots for Beside. A Blueprint
	 * button's own Spinner keeps the look set on it unless this is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Loading")
	TObjectPtr<UPrismSpinnerStyle> LoadingSpinnerStyle;

	/** How much of the work is done, 0..1, for Busy Mode Fill. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Loading", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1", EditCondition = "BusyMode == EPrismButtonBusyMode::Fill", EditConditionHides))
	float LoadingProgress = 0.f;

	/** Turns while loading, in Replace and Beside. Created by the button when it has no Blueprint. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismSpinner> Spinner;

	/** Fills while loading, in Fill, and while the button is held. Created by the button when it has no Blueprint. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismLoadingFill> LoadingFill;

private:
	/** The style in use: the button's own asset, or the one the theme has for the Variant Name or the Variant. Null: the Variant's built-in look. */
	const UPrismButtonStyle* GetActiveStyle() const;

	/** The look the background shows: the style's, or the Variant's built-in one. */
	const FPrismInteractiveLook& GetActiveLook() const;

	/** A button without a Blueprint: moves its spinner to where the Busy Mode shows it and gives it the mode's look. */
	void ArrangeNativeSpinner();

	/** Gives the icon widgets their icons and size and, without a Blueprint, the space to the label. */
	void ApplyIcons();

	/** Shows or hides the label, icons, spinner and fill for the loading state. */
	void ApplyLoadingParts(bool bLoadingShown);

	/** Shows what the fill stands for now: the work of Busy Mode Fill, else a hold, else nothing. */
	void ApplyFill();

	/** Runs the timer that takes the fill back while it stands further than the hold. */
	void UpdateRewindTimer();

	/** Whether the fill shows the work's progress. */
	bool bFillShowsLoading = false;
	/** How much of the hold is done, and how far the fill stands: they differ while the fill goes back. */
	float HoldProgress = 0.f;
	float ShownHold = 0.f;
	TWeakPtr<FActiveTimerHandle> RewindTimer;

	/** The theme's style for the Variant Name. */
	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** The content of a button without a Blueprint: the fill, the row over it, and a centred spinner over the row. */
	UPROPERTY(Transient)
	TObjectPtr<UOverlay> NativeContent;

	/** The leading icon, the label and the trailing icon; then the spinner of Busy Mode Beside. */

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> NativeRow;
};
