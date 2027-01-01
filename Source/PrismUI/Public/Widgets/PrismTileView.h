#pragma once

#include "CoreMinimal.h"
#include "CommonTileView.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismDragStyle.h"
#include "Styles/PrismNamedStyle.h"
#include "Styles/PrismScrollStyle.h"
#include "PrismTileView.generated.h"

class SPrismDropMark;
class SPrismScrollBar;
class SPrismScrollFrame;
class UPrismDragGhost;
class UPrismItemDrag;
class UPrismTheme;
class UPrismTooltipPresenter;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismItemDragEvent, UPrismItemDrag*, Drag);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismItemDragStateEvent, bool, bDragging);

/**
 * CommonUI's Tile View with a Prism scroll bar: a grid of entries, such as an inventory or a character roster.
 *
 * Items, entry widgets, selection, scrolling, navigation and focus are CommonUI's Tile View, unchanged: tiles are
 * made only for what is visible and reused while scrolling. An entry that is a Prism Button (any CommonUI button)
 * shows the view's selection as its Selected state. What Prism adds is the bar and its frame, as on the Prism Scroll
 * Box: a themed track and thumb, beside the tiles or over their edge, edge strips, and scrolling with the right stick.
 *
 * With Allow Drag Drop on, an item can be carried to another place, in this view or in another Prism Tile View that has it
 * on: with the mouse, and with keys or a gamepad (the Move Action of the Prism UI settings picks it up, directions carry it,
 * accept puts it down, back gives up). The game says where it may go and does what the drop means. An empty place is an
 * item of the game too: an item object that stands for nothing.
 */
UCLASS(meta = (DisplayName = "Prism Tile View"))
class PRISMUI_API UPrismTileView : public UCommonTileView, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismTileView(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetStyle(UPrismScrollStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetLook(const FPrismScrollLook& InLook);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetBarVisibility(EPrismScrollBarVisibility InVisibility);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetBarPlacement(EPrismScrollBarPlacement InPlacement);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetShowEdgeShadows(bool bInShow);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismScrollLook& GetEffectiveLook() const;

	/** Asked before an item is picked up. Call Refuse on the drag for one that stays where it is, such as an empty place. */
	UPROPERTY(BlueprintAssignable, Category = "Prism|Drag and Drop")
	FPrismItemDragEvent OnCanPickUp;

	/**
	 * Asked on the view an item is carried over, for each place it comes to and again when it is put down. Call Refuse on
	 * the drag when it cannot go there. Not asked for the place it was taken from.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Prism|Drag and Drop")
	FPrismItemDragEvent OnCanDrop;

	/**
	 * An item was put down on a place of this view. Nothing has moved yet: change the game's data here (move, swap or stack)
	 * and refresh the entries of both places.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Prism|Drag and Drop")
	FPrismItemDragEvent OnItemDropped;

	/** An item of this view was picked up, or is no longer carried: put down or not. For the keys a screen shows meanwhile. */
	UPROPERTY(BlueprintAssignable, Category = "Prism|Drag and Drop")
	FPrismItemDragStateEvent OnDragStateChanged;

	/**
	 * Picks an item of this view up as the Move Action does, to be carried with keys or a gamepad. For a Move row in a menu.
	 * Returns false when Allow Drag Drop is off or the game refuses it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	bool PickUpItem(UObject* Item);

	/** Puts the item that is carried out of this view back where it was. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void CancelItemDrag();

	/** The item that is carried out of this view now, or none. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Tile View")
	UPrismItemDrag* GetItemDrag() const;

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetDragStyle(UPrismDragStyle* InStyle);

	/** Uses the drag style the theme has by this name. None returns to the theme's Drag.Default, or else the built-in design. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetDragStyleName(FName InName);

	const FPrismDragLook& GetEffectiveDragLook() const;

	/** The mark over the place an item is carried over. Null while Allow Drag Drop is off. */
	TSharedPtr<SPrismDropMark> GetDropMark() const { return DropMark; }

	/** The states the thumb currently shows. */
	EPrismWidgetState GetThumbStateFlags() const;

	TSharedPtr<SPrismScrollBar> GetPrismScrollBar() const { return MyBar; }
	TSharedPtr<SPrismScrollFrame> GetScrollFrame() const { return MyFrame; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UListViewBase
	virtual TSharedRef<STableViewBase> RebuildListWidget() override;
	virtual UDragDropOperation* HandleListEntryDragDetected(const FGeometry& MyGeometry, const FPointerEvent& PointerEvent, UUserWidget& EntryWidget) override;
	virtual TOptional<EItemDropZone> HandleListEntryCanAcceptDrop(const FDragDropEvent& DropEvent, EItemDropZone DropZone, UUserWidget& EntryWidget) override;
	virtual FReply HandleListEntryAcceptDrop(const FDragDropEvent& DropEvent, EItemDropZone DropZone, UUserWidget& EntryWidget) override;
	virtual void HandleListEntryDragEnter(const FDragDropEvent& DropEvent, UUserWidget& EntryWidget) override;
	virtual void HandleListEntryDragLeave(const FDragDropEvent& DropEvent, UUserWidget& EntryWidget) override;
	virtual void HandleListEntryDragCancelled(const FDragDropEvent& DropEvent) override;

	/**
	 * Resolves the track, the edge strips and the measurements with the current theme and hands them to Slate, with
	 * the bar's placement and the right stick.
	 */
	void ApplyLook();

	/** Resolves the thumb for the current states. bAnimate plays the look's transition. */
	void ApplyThumb(bool bAnimate);

	void HandleBarInteractionChanged();

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismScrollStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismScrollLook Look;

	/** When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	EPrismScrollBarVisibility BarVisibility = EPrismScrollBarVisibility::WhenNeeded;

	/** Beside the tiles (the view for them gets narrower) or over their edge (it keeps its size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	EPrismScrollBarPlacement BarPlacement = EPrismScrollBarPlacement::Beside;

	/** Beside: space between the tiles and the bar. Overlay: space between the bar and the tiles' edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar", meta = (ClampMin = "0"))
	float BarGap = 4.f;

	/** Strips over the tiles at the edges that have more beyond them. Their look is the style's Edge Shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	bool bShowEdgeShadows = true;

	/**
	 * The gamepad's right stick scrolls the tiles (up and down, or left and right for a horizontal view) while focus is
	 * in the view. It moves the view, not the selection.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Gamepad")
	bool bRightStickScroll = true;

	/** Slate units per second with the stick tilted all the way. The same at any frame rate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Gamepad", meta = (ClampMin = "0", EditCondition = "bRightStickScroll"))
	float RightStickSpeed = 1200.f;

	/** The design of a carried item and of the places it is carried over. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Drag and Drop", meta = (EditCondition = "bAllowDragDrop"))
	TObjectPtr<UPrismDragStyle> DragStyle;

	/** A drag style the theme has by this name. None, or a name the theme does not have: the theme's Drag.Default, or else the built-in design. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Drag and Drop", meta = (EditCondition = "bAllowDragDrop && DragStyle == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetDragStyleOptions"))
	FName DragStyleName;

	/** Slate units per second the view scrolls while an item is held at its edge with the mouse. 0 does not scroll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Drag and Drop", meta = (ClampMin = "0", EditCondition = "bAllowDragDrop"))
	float DragScrollSpeed = 700.f;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismScrollBar> MyBar;
	TSharedPtr<SPrismScrollFrame> MyFrame;
	FPrismThemeBinding ThemeBinding;

private:
	friend class FPrismItemCarry;

	/** Whether items are carried Prism's way: not when the view names a drag operation of the game's own. */
	bool UsesItemDrag() const;
	TSubclassOf<UPrismItemDrag> GetItemDragClass() const;
	bool HandleViewKey(const FKeyEvent& KeyEvent);

	// What carrying an item needs of a view.

	UObject* FindItemOf(const UUserWidget* Entry) const;

	void FocusItem(UObject& Item, int32 UserIndex);

	/** The item one step on in that direction. bAcrossLines: past the end of a line, as Wrap Horizontal Navigation says. */
	UObject* FindNeighbour(UObject& Item, EUINavigation Direction, bool bAcrossLines) const;

	/** Where an item's tile is on the screen, in viewport units. False while it has no tile. */
	bool GetTileRectangle(const UObject& Item, FBox2D& OutRectangle) const;

	/** The tiles whose centre is in view, with where they are in viewport units. */
	void ForEachShownTile(TFunctionRef<void(UObject&, const FBox2D&)> Visit) const;
	UObject* FindItemAt(FVector2D ScreenPosition) const;

	void ShowDragGhost(UObject& Item);
	void MoveDragGhost(FVector2D Centre);
	void HideDragGhost();

	void ShowDropMark(UObject& Item, bool bAllowed, const FText& Reason);
	void HideDropMark();
	/** Keeps the mark on the place's tile, which comes and goes as the view scrolls, and the reason beside it. */
	void UpdateDropMark();

	/** Share is how far into the edge's zone the pointer is, below 0 at the start of the view. */
	void ScrollWhileDragging(float Share, float DeltaTime);

	UPROPERTY(Transient)
	FPrismNamedStyle NamedDragStyle;

	/** Kept from one drag to the next. */
	UPROPERTY(Transient)
	TObjectPtr<UPrismDragGhost> DragGhost;

	UPROPERTY(Transient)
	TObjectPtr<UPrismTooltipPresenter> DropReason;

	TSharedPtr<SPrismDropMark> DropMark;
	TWeakObjectPtr<UObject> MarkedItem;
	/** Where the reason was placed last. */
	FBox2D ReasonPlace;
};
