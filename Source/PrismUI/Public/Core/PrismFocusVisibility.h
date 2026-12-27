#pragma once

#include "CoreMinimal.h"
#include "CommonInputTypeEnum.h"
#include "Input/Events.h"

class SWidget;
class ULocalPlayer;

/**
 * When a control shows its focus ring. The ring is for people who move with keyboard or gamepad and need to see where
 * they are; a mouse user never needs it.
 */
namespace PrismFocusVisibility
{
	/** The cause of the focus a user has on Widget or on a widget inside it; unset when no user's focus is there. */
	PRISMUI_API TOptional<EFocusCause> FindCause(const TSharedPtr<const SWidget>& Widget);

	/**
	 * Whether focus that came for Cause shows the ring while the player's input is InputType. Navigation shows it, a
	 * pointer never does. Focus given by code (CommonUI gives it when a screen opens) shows it only with a gamepad:
	 * CommonUI counts keyboard and mouse as one input, and a mouse user often opens a menu with a key (Escape). A
	 * keyboard user sees the ring from the first navigation key on.
	 */
	PRISMUI_API bool ShouldShow(EFocusCause Cause, ECommonInputType InputType);

	/** ShouldShow with the player's current input type; mouse and keyboard when there is no player. */
	PRISMUI_API bool ShouldShow(EFocusCause Cause, const ULocalPlayer* Player);

	/** The player's current input type; mouse and keyboard when there is no player. */
	PRISMUI_API ECommonInputType GetInputType(const ULocalPlayer* Player);
}
