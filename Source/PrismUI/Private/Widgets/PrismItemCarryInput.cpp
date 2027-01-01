// What the player presses while an item is carried.

#include "Widgets/PrismItemCarry.h"

#include "Framework/Application/SlateApplication.h"
#include "Widgets/PrismMenuHighlight.h"
#include "Widgets/PrismTileView.h"

bool FPrismItemCarry::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	if (bEnded || static_cast<int32>(InKeyEvent.GetUserIndex()) != UserIndex)
	{
		return false;
	}
	const EPrismMenuKey Key = FPrismMenuHighlight::ReadKey(InKeyEvent);
	const bool bPressed = !InKeyEvent.IsRepeat();
	if (!bWithKeys)
	{
		if (Key != EPrismMenuKey::Back)
		{
			return false;
		}
		Cancel();
		return true;
	}
	if (InKeyEvent.IsAltDown() || InKeyEvent.IsControlDown() || InKeyEvent.IsCommandDown())
	{
		// Keys of the system and of tools.
		return false;
	}
	switch (Key)
	{
	case EPrismMenuKey::Up: Move(EUINavigation::Up); break;
	case EPrismMenuKey::Down: Move(EUINavigation::Down); break;
	case EPrismMenuKey::Left: Move(EUINavigation::Left); break;
	case EPrismMenuKey::Right: Move(EUINavigation::Right); break;
	case EPrismMenuKey::Accept:
		if (bPressed)
		{
			Drop();
		}
		break;
	case EPrismMenuKey::Back:
		if (bPressed)
		{
			Cancel();
		}
		break;
	default:
		break;
	}
	// The other keys do nothing while an item is in the air: they would act on it, or on the place it is over.
	return true;
}

bool FPrismItemCarry::HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent)
{
	if (bEnded || !bWithKeys || static_cast<int32>(InAnalogInputEvent.GetUserIndex()) != UserIndex)
	{
		return false;
	}
	const EUINavigation Direction = SlateApp.GetNavigationDirectionFromAnalog(InAnalogInputEvent);
	if (Direction != EUINavigation::Invalid)
	{
		Move(Direction);
	}
	return true;
}

bool FPrismItemCarry::HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	if (bEnded || !bWithKeys)
	{
		return false;
	}
	// Carried with the keys, and then the player takes the mouse: a click on a place puts it down there.
	if (MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FVector2D Pointer = MouseEvent.GetScreenSpacePosition();
		for (UPrismTileView* View : FindViews())
		{
			if (UObject* Item = View->FindItemAt(Pointer))
			{
				MoveTo(*View, *Item);
				Drop();
				return true;
			}
		}
	}
	Cancel();
	return true;
}

bool FPrismItemCarry::HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
	return HandleMouseButtonDownEvent(SlateApp, MouseEvent);
}

bool FPrismItemCarry::HandleMouseWheelOrGestureEvent(FSlateApplication& SlateApp, const FPointerEvent& InWheelEvent, const FPointerEvent* InGestureEvent)
{
	// The wheel would scroll the place the item is over out of sight.
	return !bEnded && bWithKeys;
}
