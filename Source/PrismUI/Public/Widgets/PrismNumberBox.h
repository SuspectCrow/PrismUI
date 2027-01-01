#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismNamedStyle.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "PrismNumberBox.generated.h"

class SPrismNumberBox;
class UPrismTheme;
enum class EPrismNumberStep : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismNumberBoxEvent, double, Value);

/**
 * A number the player types or moves with "-" and "+": how many to buy, a field of view, a frame limit. For a value set by
 * feel, such as a volume, use a Prism Slider; for a few named choices a Prism Stepper.
 *
 * Left and right (arrow keys, D-pad, left stick) move the number by a step; up and down move the focus on. Held, a key or
 * a button goes on, and after ten steps in large steps. Page Up and Page Down are a large step, Home and End go to the
 * limits.
 *
 * A click on the number, Enter or a digit starts typing. Enter keeps what was typed, and so does moving the focus away;
 * Escape drops it. A number outside the limits becomes the nearest one. The gamepad does not type: for a long way give it
 * a button of your own, such as "All", that calls Set Value.
 */
UCLASS(meta = (DisplayName = "Prism Number Box"))
class PRISMUI_API UPrismNumberBox : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismNumberBox(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Number Box")
	double GetValue() const { return Value; }

	/** Sets the number from code, inside the limits and on a step. On Value Changed does not fire. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetValue(double InValue);

	/** The number without its digits after the point. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Number Box")
	int32 GetWholeValue() const { return WholeValue; }

	/** Sets the number from code, as Set Value does. The whole number it already has changes nothing, so digits after the point stay. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetWholeValue(int32 InValue);

	/** The number as the box shows it, in its Value Format. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Number Box")
	FText GetValueText() const;

	/** Sets both limits and turns them on: how many the player can pay for, for example. The number moves inside them. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetRange(double InMinValue, double InMaxValue);

	/** Sets Step Size and Large Step. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetSteps(double InStepSize, double InLargeStep);

	/** How the number is written: the text around it ("{Value}%"), the digits after the point and the thousands separators. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetValueFormat(const FText& Format, int32 InDecimals = 0, bool bInUseGrouping = true);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetShowButtons(bool bInShow);

	//~ Appearance

	/** Uses a style asset for the box's design. Null returns to the Style Name or the Look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetStyle(UPrismNumberBoxStyle* InStyle);

	/** Uses the style the theme has by this name. None returns to the Look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetStyleName(FName InName);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Number Box")
	void SetLook(const FPrismNumberBoxLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/** The look in use: the Style's, the theme's by name, or its own. */
	const FPrismNumberBoxLook& GetEffectiveLook() const;

	/** The states the frame shows. */
	EPrismWidgetState GetStateFlags() const;

	/** The player moved the number or typed another one. While something is held it fires for every step. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Number Box")
	FPrismNumberBoxEvent OnValueChanged;

	/** The player is done with a change: let go of what was held, or ended typing. For what is expensive to apply. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Number Box")
	FPrismNumberBoxEvent OnValueCommitted;

	/** For tests and tools. */
	TSharedPtr<SPrismNumberBox> GetSlateNumberBox() const { return MyBox; }

	//~ UWidget
	virtual void SetIsEnabled(bool bInIsEnabled) override;
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** The number. A view model can bind to it both ways. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetValue", BlueprintSetter = "SetValue", Category = "Value")
	double Value = 0.0;

	/**
	 * Value for a view model's Integer field: a field of that type binds both ways here, not to Value, because the engine allows no
	 * conversion in a two-way binding.
	 */
	UPROPERTY(Transient, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetWholeValue", BlueprintSetter = "SetWholeValue", Category = "Value")
	int32 WholeValue = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (InlineEditConditionToggle))
	bool bHasMinValue = true;

	/** The lowest number. Off: no end on that side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (EditCondition = "bHasMinValue"))
	double MinValue = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (InlineEditConditionToggle))
	bool bHasMaxValue = true;

	/** The highest number. Off: no end on that side. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (EditCondition = "bHasMaxValue"))
	double MaxValue = 100.0;

	/**
	 * The distance between allowed numbers, which are its multiples and the two limits: with 5 and a lowest number of 1 they
	 * are 1, 5, 10... 0 allows every number the Decimals can show.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (ClampMin = "0"))
	double StepSize = 1.0;

	/**
	 * After ten steps, holding goes on in steps of this size and stops at its multiples (10, 20, 30). Page Up and Page Down
	 * use it too. 0: holding keeps its step.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value", meta = (ClampMin = "0"))
	double LargeStep = 10.0;

	/** The "-" and "+" beside the number, for the mouse. They never take the focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value")
	bool bShowButtons = true;

	/** Digits after the point, always shown. 0 is a whole number, and no point can be typed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text", meta = (ClampMin = "0", ClampMax = "6"))
	int32 Decimals = 0;

	/** Writes the thousands separator of the player's language: 12,500. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text")
	bool bUseGrouping = true;

	/** The text around the number, which stands in as {Value}: "{Value}%", "{Value} gold". It is gone while typing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Value Text")
	FText ValueFormat = INVTEXT("{Value}");

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismNumberBoxStyle> Style;

	/**
	 * A style the theme has by this name (its Styles list), so another theme can give the box another design. None, or a name
	 * the theme does not have: the theme's NumberBox.Default while the Look below is unchanged, or else the Look. Not used
	 * while a Style is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetNumberBoxStyleOptions"))
	FName StyleName;

	/** This box's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismNumberBoxLook Look;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

private:
	/** The step in use: Step Size, or the last digit shown. */
	double GetStep() const;
	/** The large step in use, a multiple of the step, or the step when there is none. */
	double GetLargeStep() const;
	/** The nearest allowed number. */
	double ToAllowed(double InValue) const;

	FText FormatValue(double InValue) const;

	/** Stores a number and shows it, and tells the bindings when it is a different one. */
	void StoreValue(double InValue);
	void RefreshValue();
	/** Gives the number the room of the widest one. */
	void RefreshWidth();

	/** Finds the style and shows everything again. */
	void RefreshStyle();
	void RefreshLook();
	void RefreshStates(bool bAnimate);

	bool HandleStep(int32 Direction, EPrismNumberStep Step);
	void HandleStepsDone();
	FString HandleGetEditText() const;
	void HandleTyped(const FString& Text);
	bool HandleIsAcceptPress() const;
	void HandleInteractionChanged();

	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** The player moved the number and has not let go yet. */
	bool bCommitPending = false;
	/** Whether the pointer or visible focus is on the box, to hear it arrive. */
	bool bPointedAt = false;

	TSharedPtr<SPrismNumberBox> MyBox;
	FPrismThemeBinding ThemeBinding;
};
