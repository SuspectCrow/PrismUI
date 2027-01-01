#pragma once

#include "CoreMinimal.h"
#include "Input/Events.h"

class UUserWidget;

/** What a key asks of an open menu. */
enum class EPrismMenuKey : uint8
{
	None,
	Up,
	Down,
	Left,
	Right,
	/** Tab and Shift+Tab. */
	Next,
	Previous,
	Accept,
	Back
};

/**
 * The one highlight of an open menu, which the keys, the gamepad and the pointer all move: the rules that the dropdown of a
 * Prism Select and a Prism Menu share. The menu keeps which row it is on.
 */
struct PRISMUI_API FPrismMenuHighlight
{
	/** What moved the highlight last. Navigation for the keys; set by code when the menu opens or its rows change. */
	EFocusCause Cause = EFocusCause::SetDirectly;

	/**
	 * The pointer is at this position, on a row. Returns whether the highlight goes there: a pointer that rests while the
	 * keys scroll the rows, or while the rows change under it, does not take it; only one that moved, or the wheel after it.
	 */
	bool TakesPointer(FVector2D PointerPosition);

	/** The menu opens with the pointer here: a row that appears under it does not take the highlight until the pointer moves. */
	void RestPointer(FVector2D PointerPosition) { LastPointerPosition = PointerPosition; }

	/**
	 * Reads a key by the navigation config. Tab is read by key, because a config may turn Tab navigation off. Without this a
	 * menu would let Tab move the focus to its rows one by one and then out of the open menu.
	 */
	static EPrismMenuKey ReadKey(const FKeyEvent& KeyEvent);

	/**
	 * Whether a click on the menu is the gamepad's accept button. CommonUI sends that button as a click at the focused
	 * widget's centre, before any key handling: in a menu that is not the highlighted row, so the menu takes it as accept.
	 */
	static bool IsGamepadAccept(const UUserWidget& Menu);

private:
	/** Where the pointer was at its last event on a row. */
	FVector2D LastPointerPosition = FVector2D(-UE_BIG_NUMBER);
};
