#pragma once

#include "CoreMinimal.h"
#include "Components/StackBox.h"
#include "PrismRadioGroup.generated.h"

class UCommonButtonBase;
class UCommonButtonGroupBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismGroupSelectionChangedEvent, int32, SelectedIndex, UCommonButtonBase*, SelectedButton);

/**
 * A row or column of options of which one is selected.
 *
 * Every CommonUI button placed in it becomes an option: Prism Radio Buttons, Prism Buttons (a segmented control), or
 * a Blueprint of your own with any layout inside. Other widgets (a heading, a divider) can sit between the options
 * and are left alone. Options can be placed in the designer or added and removed while the game runs.
 *
 * The selection rules are CommonUI's button group, which this widget owns: selecting one option deselects the rest.
 * Indices count options only, in the order they appear.
 */
UCLASS(meta = (DisplayName = "Prism Radio Group"))
class PRISMUI_API UPrismRadioGroup : public UStackBox
{
	GENERATED_BODY()

public:
	UPrismRadioGroup();

	/**
	 * Adds an option made from Entry Class. When the entry is a Prism Radio Button, Check Box or Button, the label is
	 * set on it; other classes ignore the label.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Radio Group")
	UCommonButtonBase* AddOption(FText Label);

	/** Removes the option at an index. If it was selected and a selection is required, the first option takes over. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Radio Group")
	void RemoveOptionAt(int32 Index);

	/** Removes every option. Widgets that are not options stay. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Radio Group")
	void ClearOptions();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Radio Group")
	int32 GetOptionCount() const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Radio Group")
	UCommonButtonBase* GetOptionAt(int32 Index) const;

	/** The selected option's index, or -1 when nothing is selected. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Radio Group")
	int32 GetSelectedIndex() const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Radio Group")
	UCommonButtonBase* GetSelectedOption() const;

	/** Selects an option. -1 clears the selection (ignored while a selection is required). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Radio Group")
	void SetSelectedIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Radio Group")
	void ClearSelection();

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Radio Group")
	void SetSelectionRequired(bool bInSelectionRequired);

	/** The CommonUI group behind this widget, for its other events (hovered, clicked, double-clicked). */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Radio Group")
	UCommonButtonGroupBase* GetButtonGroup() const { return ButtonGroup; }

	/** The selection changed. Index -1 and no button mean the selection was cleared. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Radio Group")
	FPrismGroupSelectionChangedEvent OnSelectionChanged;

	//~ UWidget
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

	/** Creates the group when needed and makes it hold exactly the buttons among the children, in order. */
	void SyncGroup();

	/** The class Add Option uses when Entry Class is empty. */
	virtual TSubclassOf<UCommonButtonBase> GetDefaultEntryClass() const;

	/** Creates an option of a class, fills it and adds it. */
	UCommonButtonBase* AddOptionOfClass(TSubclassOf<UCommonButtonBase> OptionClass, const FText& Label);

	/** Called for every option Add Option creates, before it is added. */
	virtual void InitializeOption(UCommonButtonBase* Option, const FText& Label);

	virtual void HandleGroupSelectionChanged(UCommonButtonBase* Button, int32 Index);
	void HandleGroupSelectionCleared();

	/** An option was clicked, selected already or not. */
	virtual void HandleGroupButtonClicked(UCommonButtonBase* Button, int32 Index) {}

	/** Takes over the group's selected index and tells the bindings when it changed. */
	void SyncSelectedIndex();

	/** The widget class Add Option creates. Any CommonUI button; a Prism Radio Button when empty. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio Group")
	TSubclassOf<UCommonButtonBase> EntryClass;

	/** One option is always selected: the first one to begin with, and the selected one cannot be clicked off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio Group")
	bool bSelectionRequired = false;

	/** The option selected when the group is built. -1 selects none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Radio Group", meta = (ClampMin = "-1"))
	int32 DefaultSelectedIndex = -1;

	/** The selected option's index, or -1. A view model can bind to it both ways. */
	UPROPERTY(Transient, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetSelectedIndex", BlueprintSetter = "SetSelectedIndex", Category = "Prism UI|Radio Group")
	int32 SelectedIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TObjectPtr<UCommonButtonGroupBase> ButtonGroup;

private:
	bool bDefaultApplied = false;

	/** Set while the group is refilled, when its selection passes through values nobody chose. */
	bool bRefillingGroup = false;
};
