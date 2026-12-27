#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/PrismListView.h"
#include "Components/MenuAnchor.h"
#include "Styles/PrismScrollStyle.h"
#include "Core/PrismMotion.h"
#include "Widgets/PrismButtonBase.h"
#include "Widgets/PrismTooltip.h"
#include "PrismSelectParts.generated.h"

class FActiveTimerHandle;
class UPrismIcon;
class UPrismIndicator;
class UPrismSelect;
class UPrismShape;
class UPrismStateShape;
class UPrismText;
class UPrismTextInput;
class UPrismTooltipPresenter;
class USizeBox;
struct FPrismSelectLook;

/**
 * A ready-made item for a Prism Select: a label, a value to tell options apart, and room for anything else.
 * A select takes any object as an item; this one is for when a label is all that is needed.
 */
UCLASS(BlueprintType)
class PRISMUI_API UPrismSelectOption : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	FText Label;

	/** An identifier for code: the option's meaning, independent of the label's language. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	FName Value;

	/** Shown beside the option's row while it is highlighted. Empty shows none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	FPrismTooltipContent Tooltip;

	/** Whatever the option stands for: a data asset, a save slot, a player state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option")
	TObjectPtr<UObject> Payload;
};

/**
 * The menu anchor of a Prism Select. The dropdown draws its own panel, so the engine's menu background (which would
 * show as a box around it) is off; the engine only allows that before the Slate widget exists, hence a subclass.
 */
UCLASS(NotBlueprintable, HideDropdown)
class PRISMUI_API UPrismSelectAnchor : public UMenuAnchor
{
	GENERATED_BODY()

public:
	UPrismSelectAnchor(const FObjectInitializer& ObjectInitializer);
};

/**
 * The list inside a Prism Select's dropdown: a Prism List View that can be told its entry class from code and knows
 * which select it belongs to. It keeps the dropdown's plain scrolling: the bar only while the rows do not all fit, no
 * edge strips, no right stick, no scroll animation (the highlight is scrolled into view at once).
 */
UCLASS(NotBlueprintable, HideDropdown, meta = (DisplayName = "Prism Select List"))
class PRISMUI_API UPrismSelectList : public UPrismListView
{
	GENERATED_BODY()

public:
	UPrismSelectList(const FObjectInitializer& ObjectInitializer);

	void SetEntryClass(TSubclassOf<UUserWidget> InEntryClass) { EntryWidgetClass = InEntryClass; }

	TWeakObjectPtr<UPrismSelect> OwnerSelect;
};

/**
 * The row a Prism Select shows for an item when no Entry Class is set: the item's text and a check mark while the
 * item is selected. It lights up while it is the dropdown's highlight; the pointer, the keys and the gamepad all move
 * that one highlight.
 *
 * To design rows of your own, make a widget Blueprint that implements User Object List Entry and set it as the
 * select's Entry Class; "Find Select For Entry" gives such a row its select.
 */
UCLASS(meta = (DisplayName = "Prism Select Entry"))
class PRISMUI_API UPrismSelectEntry : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	/** Shows the item's text and whether it is selected, as the owning select has them now. */
	void RefreshFromSelect();

	/**
	 * Takes the row design from the owning select's look. Only for the built-in row: a Blueprint row (Entry Class)
	 * keeps the design it was made with.
	 */
	void ApplySelectLook();

	UPrismText* GetLabel() const { return Label; }

	/** What shows the option's tooltip, once the row was highlighted with one to show. */
	UPrismTooltipPresenter* GetTooltipPresenter() const { return TooltipPresenter; }

	//~ UUserWidget
	virtual bool Initialize() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

protected:
	//~ IUserObjectListEntry
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual void NativeOnItemSelectionChanged(bool bIsSelected) override;
	virtual void NativeOnEntryReleased() override;

	//~ UUserWidget
	virtual void NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent) override;

	void BuildDefaultWidgetTree();
	void UpdateStates(bool bAnimate);

	/** Asks for the item's tooltip while the row is highlighted, and hides it when it is not. */
	void UpdateTooltip();

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> Label;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIndicator> CheckMark;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPrismTooltipPresenter> TooltipPresenter;

	TWeakObjectPtr<UObject> Item;
	/** The row is the dropdown's highlight: the list's own selection, which is not the select's. */
	bool bHighlighted = false;
	bool bChosen = false;
	/** The tree was built here, not designed in a Blueprint, so the select's look applies to it. */
	bool bBuiltInTree = false;
};

/**
 * The dropdown of a Prism Select: a panel with an optional search field and the list.
 *
 * It has one cursor, the highlight. Up and Down, Tab and Shift+Tab, the gamepad and the pointer all move it; Enter or
 * the gamepad's accept button chooses the highlighted row; Escape or back closes the dropdown. Keyboard focus stays on
 * the search field, or on the list when there is none, so it never moves to a row or out of the open dropdown.
 *
 * CommonUI turns the gamepad's accept button into a mouse click on the focused widget before any widget sees the
 * key. Inside the dropdown that click would land on the search field or the middle of the list, so the dropdown
 * takes such a click as accept on the highlighted row.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Prism Select Menu"))
class PRISMUI_API UPrismSelectMenu : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Joins the dropdown to its select and takes the select's look. */
	void Setup(UPrismSelect* InOwner, TSubclassOf<UUserWidget> InEntryClass);

	/** Applies a select look to the panel, the search field's spacing and the built-in rows on screen. */
	void ApplyLook(const FPrismSelectLook& InLook);

	/** Shows these items, sized for their number up to the height limit. */
	void SetItems(const TArray<UObject*>& InItems, float EntryHeight, float MaxListHeight);
	void SetSearchVisible(bool bVisible, const FText& HintText);
	void SetMinWidth(float InMinWidth);
	void ClearSearch();

	/** Puts the highlight on an item (or the first one) and gives the list or the search field focus. */
	void PrepareForOpen(UObject* ItemToHighlight);

	/** Tells the rows on screen to show the select's current selection. */
	void RefreshEntries();

	/** Puts the highlight on an item without scrolling, as the pointer does. */
	void HighlightItem(UObject* Item);

	/**
	 * The pointer is on this item's row. A pointer that rests while the keys scroll the list, or while the search changes
	 * its rows, does not take the highlight: only one that moved, or the wheel after it.
	 */
	void HighlightUnderPointer(UObject* Item, FVector2D PointerPosition);

	/** What moved the highlight last. Navigation for the keys; set by code when the dropdown opens or its rows change. */
	EFocusCause GetHighlightCause() const { return HighlightCause; }

	/** The widget that keeps keyboard focus while the dropdown is open: the search field, or the list. */
	UWidget* GetKeyTarget() const;

	UPrismSelectList* GetList() const { return List; }

	//~ UUserWidget
	virtual bool Initialize() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UUserWidget
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	void BuildDefaultWidgetTree();
	void HandleItemClicked(UObject* ClickedItem);

	/**
	 * Chooses the highlighted row, as Enter or the gamepad's accept button does. When that closes the dropdown, focus
	 * goes back to the header so keyboard and gamepad navigation carry on from there.
	 */
	void AcceptHighlighted();

	/**
	 * Moves the highlight one row up (-1) or down (+1) and scrolls it into view. At the ends it stops, or with bWrap
	 * goes round to the other end (Tab cycles; the arrows do not).
	 */
	void MoveHighlight(int32 Direction, bool bWrap = false);

	void PlayHighlightSound();

	/**
	 * Scrolls the list the least that shows the whole row. The engine's own scroll-into-view counts a row cut by the
	 * bottom edge as shown and leaves it there; every row here is one Entry Height tall, so it can be worked out.
	 */
	void ScrollRowIntoView(int32 Index);

	/** Closes the dropdown from the keyboard or gamepad and puts focus back on the header, so navigation goes on. */
	void CloseAndRefocusHeader();

	UFUNCTION()
	void HandleSearchChanged(const FText& NewText);

	UPROPERTY(Transient)
	TObjectPtr<UPrismShape> Panel;

	UPROPERTY(Transient)
	TObjectPtr<UPrismTextInput> Search;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> ListBox;

	/** How many rows fit in the list's height, a fraction when the last one is cut. Set with the items. */
	float VisibleRows = 0.f;

	EFocusCause HighlightCause = EFocusCause::SetDirectly;

	/** Where the pointer was at its last event on a row. */
	FVector2D LastPointerPosition = FVector2D(-UE_BIG_NUMBER);

	UPROPERTY(Transient)
	TObjectPtr<UPrismSelectList> List;

	TWeakObjectPtr<UPrismSelect> OwnerSelect;
};

/**
 * The part of a Prism Select that is always visible: a button showing the current choice (or the placeholder) and an
 * arrow that turns while the dropdown is open.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Prism Select Header"))
class PRISMUI_API UPrismSelectHeader : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	UPrismSelectHeader(const FObjectInitializer& ObjectInitializer);

	/** Sets the text. A placeholder is shown in the colour of secondary text. */
	void SetDisplayText(const FText& InText, bool bIsPlaceholder);
	void SetOpen(bool bInOpen);

	UPrismText* GetLabel() const { return Label; }
	UPrismIndicator* GetArrow() const { return Arrow; }
	UPrismIcon* GetArrowIcon() const { return ArrowIcon; }

	/** Moves the Arrow Icon's turn on by DeltaSeconds. Its timer calls this; tests call it directly. */
	void AdvanceArrowTurn(float DeltaSeconds);

protected:
	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void RefreshStyle() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;

	/** The owning select's look, or the default one when the header stands alone. */
	const FPrismSelectLook& GetSelectLook() const;

	/** A placeholder has a colour of its own, except while the look's Disabled state sets one. */
	void ApplyLabelColor();

	/** Turns the Arrow Icon to where it belongs, open or closed. */
	void TurnArrowIcon(bool bAnimate);

	UPROPERTY(Transient)
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient)
	TObjectPtr<UPrismText> Label;

	UPROPERTY(Transient)
	TObjectPtr<UPrismIndicator> Arrow;

	/** The look's Arrow Icon, in place of the Arrow. */
	UPROPERTY(Transient)
	TObjectPtr<UPrismIcon> ArrowIcon;

private:
	float ArrowAngle = 0.f;
	float ArrowFrom = 0.f;
	float ArrowTo = 0.f;
	float ArrowElapsed = 0.f;
	FPrismResolvedTransition ArrowMotion;
	TWeakPtr<FActiveTimerHandle> ArrowTimer;

	bool bOpen = false;
	bool bPlaceholder = false;
};
