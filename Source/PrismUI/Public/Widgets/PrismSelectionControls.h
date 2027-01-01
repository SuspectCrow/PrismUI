#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Styles/PrismNamedStyle.h"
#include "Widgets/PrismButtonBase.h"
#include "PrismSelectionControls.generated.h"

class UPrismIndicator;
class UPrismText;
class UPrismToggleStyle;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismCheckStateChangedEvent, bool, bIsChecked);

/**
 * An indicator with a label beside it: what a check box, a switch and a radio button have in common.
 *
 * "On" is CommonUI's selected state, so these controls work with input routing, focus, navigation and button groups
 * like any CommonUI button. Clicking the label counts as clicking the control.
 *
 * To design an entry of your own (an icon, a title and a description, a badge), make a Blueprint from one of the
 * subclasses and lay it out freely. Name a Prism Indicator "Indicator" and a Prism Text "Label" and they are driven
 * for you; both are optional.
 */
UCLASS(Abstract)
class PRISMUI_API UPrismIndicatorButton : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	UPrismIndicatorButton(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Selection")
	void SetLabelText(const FText& InText);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Selection")
	FText GetLabelText() const { return LabelText; }

	/** Uses a style asset for the control's design. Null returns to the Style Name, else the theme's default style, else the built-in design. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Selection")
	void SetPrismStyle(UPrismToggleStyle* InStyle);

	/** Uses a style the theme has by this name. None returns to the theme's default style, or else the built-in design. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Selection")
	void SetStyleName(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetToggleStyleOptions")) FName InName);

	UPrismIndicator* GetIndicator() const { return Indicator; }
	UPrismText* GetLabel() const { return Label; }

	//~ UPrismButtonBase
	/** The label paints itself with a theme colour and the indicator's built-in looks always give a content colour. */
	virtual bool UsesForegroundColor() const override;

protected:
	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void RefreshStyle() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;
	virtual const FPrismButtonSounds& GetEffectiveSounds() const override;

	/** The control's design as an asset: the box or track, its mark, the label's look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismToggleStyle> PrismStyle;

	/**
	 * A design the theme has by this name (its Styles list), so another theme can give the control another shape. None, or
	 * a name the theme does not have: the theme's default style (CheckBox.Default, Switch.Default or RadioButton.Default),
	 * or else the built-in design. In a Blueprint with its own layout the default only reaches an Indicator without a style
	 * or a look of its own.
	 * The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "PrismStyle == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetToggleStyleOptions"))
	FName StyleName;

	/** Text beside the indicator. Empty leaves the indicator alone, with no gap. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	FText LabelText;

	/** Text style of the label. A Prism Style brings its own. One changed here stays when the theme's default style is used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName LabelTypography = TEXT("Body.Medium");

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIndicator> Indicator;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> Label;

	/** What the indicator of a control built without a Blueprint draws. Set by the subclass. */
	EPrismIndicatorKind IndicatorKind = EPrismIndicatorKind::Check;

private:
	/** The style in use: the control's own asset, or the one the theme has for it. Null: the built-in design. */
	const UPrismToggleStyle* GetActiveStyle() const;

	/** The same for the label, the space beside it and the sounds, which the theme's default style leaves to a Blueprint. */
	const UPrismToggleStyle* GetLabelStyle() const;

	/** Whether the theme's default style may be used: not over what a Blueprint gave its indicator. */
	bool TakesDefaultStyle() const;
	/** The indicator has a toggle style that is not from here. */
	bool HasBlueprintStyle() const;
	void ApplyLabelColor();

	/** The theme's style for the Style Name, or its default one. */
	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** The indicator has its style from here, and not from a Blueprint. */
	bool bGaveStyle = false;
	/** That style. A Blueprint can give its indicator another one while the screen runs, which the theme's default leaves alone. */
	TWeakObjectPtr<const UPrismToggleStyle> GivenStyle;
	bool bLabelShownDisabled = false;
	/** The label has its colour from here, and not from its text style or a Blueprint. */
	bool bGaveLabelColor = false;
};

/**
 * A check box: an independent on/off choice. Each click toggles it.
 */
UCLASS(meta = (DisplayName = "Prism Check Box"))
class PRISMUI_API UPrismCheckBox : public UPrismIndicatorButton
{
	GENERATED_BODY()

public:
	UPrismCheckBox(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Selection")
	bool IsChecked() const { return GetSelected(); }

	/** Sets the state from code. On Check State Changed fires when the state really changes. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Selection")
	void SetIsChecked(bool bInIsChecked);

	/** The state changed, by a click or from code. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Selection")
	FPrismCheckStateChangedEvent OnCheckStateChanged;

protected:
	//~ UCommonButtonBase
	virtual void NativeOnSelected(bool bBroadcast) override;
	virtual void NativeOnDeselected(bool bBroadcast) override;

	/**
	 * Whether it is on. A view model can bind to it both ways. It follows CommonUI's selected state, which has no
	 * property of its own to bind to.
	 */
	UPROPERTY(Transient, BlueprintReadWrite, FieldNotify, Getter = "IsChecked", Setter = "SetIsChecked", BlueprintGetter = "IsChecked", BlueprintSetter = "SetIsChecked", Category = "Prism UI|Selection")
	bool bChecked = false;

private:
	/** Takes over the selected state and tells the bindings when it changed. */
	void SyncChecked();
};

/**
 * A switch: the same on/off choice as a check box, shown as a thumb sliding in a track. Use it for settings that
 * take effect at once.
 */
UCLASS(meta = (DisplayName = "Prism Switch"))
class PRISMUI_API UPrismSwitch : public UPrismCheckBox
{
	GENERATED_BODY()

public:
	UPrismSwitch(const FObjectInitializer& ObjectInitializer);
};

/**
 * A radio button: one choice out of several. Clicking selects it and it stays selected; a Prism Radio Group (or any
 * CommonUI button group) deselects the others.
 */
UCLASS(meta = (DisplayName = "Prism Radio Button"))
class PRISMUI_API UPrismRadioButton : public UPrismIndicatorButton
{
	GENERATED_BODY()

public:
	UPrismRadioButton(const FObjectInitializer& ObjectInitializer);
};
