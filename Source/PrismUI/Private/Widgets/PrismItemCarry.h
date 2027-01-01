#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "Types/SlateEnums.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/WeakObjectPtr.h"

class SWidget;
class UPrismItemDrag;
class UPrismTileView;
class UUserWidget;

/**
 * One item being carried between Prism Tile Views, from the pick up to the drop. There is one at a time.
 *
 * With the mouse the engine runs the drag and tells the views what the pointer is over. With keys or a gamepad the engine
 * has nothing, so this reads them: directions move the focus from place to place with the item, accept puts it down, back
 * gives up. It reads the input before CommonUI does, which would close the screen on Back; and it works only while an item
 * is carried, so a screen with nothing in the air costs nothing.
 */
class FPrismItemCarry : public IInputProcessor, public TSharedFromThis<FPrismItemCarry>
{
public:
	/** Asks the game and picks the item up. Null when the game refuses. */
	static UPrismItemDrag* Begin(UPrismTileView& View, UObject& Item, bool bWithKeys);

	static FPrismItemCarry* GetActive();

	/** The engine's drag is over by itself. bTaken: a widget of the game took the item. */
	static void HandleSlateDragEnded(const UPrismItemDrag& Drag, bool bTaken);

	/** A view gives up its Slate widgets. */
	static void HandleViewReleased(const UPrismTileView& View);

	/** Views an item can be carried over, for as long as they have a Slate widget. */
	static void AddView(UPrismTileView& View);
	static void RemoveView(const UPrismTileView& View);

	UPrismItemDrag* GetDrag() const { return Drag.Get(); }
	bool IsWithKeys() const { return bWithKeys; }

	/** The item is over this place now, or over none. The game is asked once for each place. */
	void SetTarget(UPrismTileView* View, UObject* Item);

	/**
	 * The player lets go: asks the game once more and tells it. Returns whether the item is down; over a refused place the
	 * keys keep it in the air, and the mouse gives up.
	 */
	bool Drop();

	void Cancel(bool bWithSound = true);

	//~ IInputProcessor
	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override;
	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;
	virtual bool HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override;
	virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent) override;
	virtual const TCHAR* GetDebugName() const override { return TEXT("PrismItemCarry"); }

private:
	void Start(UPrismTileView& Source);

	/** Takes everything off the screen. Nothing is carried from here on, whatever the game does next. */
	void End();

	/** Moves the focus and the item one place on. */
	void Move(EUINavigation Direction);

	/** The nearest place in that direction in another view, for when this view ends there. */
	bool FindBeyond(EUINavigation Direction, UPrismTileView*& OutView, UObject*& OutItem) const;
	void MoveTo(UPrismTileView& View, UObject& Item);

	void AskGame();
	void ShowMark();
	bool IsOverOwnPlace() const;

	/** The views of the carrying player that are on the screen and enabled. */
	TArray<UPrismTileView*, TInlineAllocator<4>> FindViews() const;
	static bool IsUsable(const UPrismTileView& View);

	void ScrollAtEdges(float DeltaTime);
	/** Makes a tile pale, and the one before it as it was. */
	void SetPaleTile(UUserWidget* Tile);
	void UpdateGhost();
	void HandleActivationChanged(bool bIsActive);

	TStrongObjectPtr<UPrismItemDrag> Drag;
	/** The tile that is pale now. The view reuses its widgets, so it can become another item's. */
	TWeakObjectPtr<UUserWidget> PaleTile;
	float OpacityBefore = 1.f;
	int32 UserIndex = 0;
	bool bWithKeys = false;
	/** Keys only: the focus has reached a view since the pick up. From then on it may not leave them. */
	bool bFocusArrived = false;
	bool bEnded = false;
};
