#pragma once

#include "CoreMinimal.h"
#include "Styles/PrismStepperStyle.h"
#include "Widgets/PrismButtonBase.h"
#include "PrismStepper.generated.h"

class UPrismSelectOption;
class UPrismStateShape;
class UPrismStepperPips;
class UPrismText;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismStepperSelectionChangedEvent, int32, SelectedIndex, UObject*, SelectedItem);

/**
 * Picks one of a few options by stepping through them: "< Medium >". Left and right (arrow keys, D-pad, left stick)
 * change the value, up and down move focus on, and the mouse clicks the arrows. For a quality setting, a language, a
 * difficulty. Many options are a Prism Select's job, a number is a Prism Slider's.
 *
 * Options work as in Prism Select: they are objects, so an option can carry anything, and Add Option makes simple
 * labelled ones. The value keeps the width of the widest option, so the arrows do not move under the pointer.
 *
 * One press is one step, however long it is held. At the ends the arrow is faded and stepping stops, unless Wrap Around
 * is on.
 *
 * Use it as it is, or make a Blueprint from it: a Prism State Shape "Background", a Prism Stepper Arrow or Prism Button
 * "PreviousButton" and "NextButton", a Prism Text "ValueText" and Prism Stepper Pips "Pips". Each is optional.
 */
UCLASS(meta = (DisplayName = "Prism Stepper"))
class PRISMUI_API UPrismStepper : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	UPrismStepper(const FObjectInitializer& ObjectInitializer);

	//~ Appearance

	/** Uses a style asset for the stepper's design. Null returns to the Look below. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetPrismStyle(UPrismStepperStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetLook(const FPrismStepperLook& InLook);

	/** The look in use: the style asset's, or the widget's own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	const FPrismStepperLook& GetEffectiveLook() const;

	//~ Options

	/** Adds a simple labelled option and returns it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	UPrismSelectOption* AddOption(FText Label, FName Value = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void AddItem(UObject* Item);

	/** Replaces all options. The selected one stays selected when it is in the new list. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetItems(const TArray<UObject*>& InItems);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void RemoveItem(UObject* Item);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void ClearItems();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	int32 GetItemCount() const { return Items.Num(); }

	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	UObject* GetItemAt(int32 Index) const;

	/** The option whose Value matches, among options made with Add Option. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	UPrismSelectOption* FindOption(FName Value) const;

	/**
	 * The text an option is shown by. A Prism Select Option gives its label; other objects give their name. Override it
	 * in a Blueprint of this class for options of your own.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "Prism UI|Stepper")
	FText GetItemText(UObject* Item) const;

	//~ Selection

	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	UObject* GetSelectedItem() const { return SelectedItem; }

	/** Index of the selected option, or -1. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	int32 GetSelectedIndex() const;

	/** Selects an option. Null clears the selection. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetSelectedItem(UObject* Item);

	/**
	 * Selects an option by its index. -1 selects none, which shows the placeholder. (Clear Selection is CommonUI's and
	 * is about the button, not its value.)
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetSelectedIndex(int32 Index);

	/** One step to the right, as the player's press does. Returns false when there is nothing further. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	bool SelectNext();

	/** One step to the left, as the player's press does. Returns false when there is nothing further. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	bool SelectPrevious();

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetWrapAround(bool bInWrapAround);

	/** The text shown while nothing is selected: "Custom" for a quality made of single choices. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Stepper")
	void SetPlaceholder(FText InPlaceholder);

	/** What the stepper shows: the selected option's text, or the placeholder. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Stepper")
	FText GetDisplayText() const;

	/** Another option was selected, by the player or from code. Index -1 and no item mean nothing is selected. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Stepper")
	FPrismStepperSelectionChangedEvent OnSelectionChanged;

	UPrismStateShape* GetBackground() const { return Background; }
	UPrismButtonBase* GetPreviousButton() const { return PreviousButton; }
	UPrismButtonBase* GetNextButton() const { return NextButton; }
	UPrismText* GetValueText() const { return ValueText; }
	UPrismStepperPips* GetPips() const { return Pips; }

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ UPrismButtonBase
	virtual bool UsesForegroundColor() const override;

protected:
	//~ UCommonButtonBase
	virtual void NativeOnHovered() override;

	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void RefreshStyle() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;

	//~ UWidget
	virtual void SynchronizeProperties() override;

	//~ UUserWidget
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent) override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

	/** Options to start with, as labels. More can be added at run time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TArray<FText> DefaultOptions;

	/** The default option selected at the start. -1 selects none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (ClampMin = "-1"))
	int32 DefaultSelectedIndex = 0;

	/** Index of the selected option, or -1. A view model can bind to it both ways. */
	UPROPERTY(Transient, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetSelectedIndex", BlueprintSetter = "SetSelectedIndex", Category = "Prism UI|Stepper")
	int32 SelectedIndex = INDEX_NONE;

	/** Stepping past the last option goes on with the first one, and the other way round. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	bool bWrapAround = false;

	/** Shown while nothing is selected, such as "Custom" for a preset the player's own settings do not match. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	FText Placeholder;

	/** The stepper's design as an asset. When set, it replaces the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismStepperStyle> PrismStyle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "PrismStyle == nullptr"))
	FPrismStepperLook Look;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismButtonBase> PreviousButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismButtonBase> NextButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> ValueText;

	/** One dot per option. Without this widget there are no dots. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismStepperPips> Pips;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Items;

	UPROPERTY(Transient)
	TObjectPtr<UObject> SelectedItem;

private:
	/** Connects the arrows to this stepper, whichever tree they came from. */
	void BindParts();

	/** The index a step from the selected option leads to, or -1 when there is nothing on that side. */
	int32 FindStepTarget(bool bForward) const;
	bool Step(bool bForward);

	/** A step the player asks for. It does nothing while the stepper takes no clicks. */
	void StepByInput(bool bForward);
	TSharedPtr<SWidget> HandleStickNavigation(EUINavigation Direction);

	/** Shows the selection as it is now, and tells the bindings and, when bSelectionChanged, the listeners. */
	void FinishSelectionChange(bool bSelectionChanged);

	/** Shows the value and the dots as they are now. */
	void RefreshValue();

	/** Gives the value the room of the widest option, so the arrows do not move under the pointer as it changes. */
	void RefreshValueWidth();

	/** Fades an arrow that has nothing on its side. */
	void RefreshArrows();

	bool bDefaultsApplied = false;

	/** Whether the stick has not come back since its last step, or since before focus came here. */
	bool bStickHeld = false;

	/** The value text's own minimum width, from before it was widened to the widest option. */
	TOptional<float> ValueMinWidth;
};
