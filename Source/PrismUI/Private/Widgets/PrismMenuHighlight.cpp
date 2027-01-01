#include "Widgets/PrismMenuHighlight.h"

#include "Blueprint/UserWidget.h"
#include "CommonInputSubsystem.h"
#include "Framework/Application/SlateApplication.h"

bool FPrismMenuHighlight::TakesPointer(FVector2D PointerPosition)
{
	const bool bMoved = !PointerPosition.Equals(LastPointerPosition, 0.5);
	LastPointerPosition = PointerPosition;
	return bMoved || Cause == EFocusCause::Mouse;
}

EPrismMenuKey FPrismMenuHighlight::ReadKey(const FKeyEvent& KeyEvent)
{
	const FSlateApplication& SlateApp = FSlateApplication::Get();
	// Tab first: a config that leaves Tab navigation on reads it as a direction of its own.
	if (KeyEvent.GetKey() == EKeys::Tab)
	{
		return KeyEvent.IsShiftDown() ? EPrismMenuKey::Previous : EPrismMenuKey::Next;
	}
	switch (SlateApp.GetNavigationDirectionFromKey(KeyEvent))
	{
	case EUINavigation::Up: return EPrismMenuKey::Up;
	case EUINavigation::Down: return EPrismMenuKey::Down;
	case EUINavigation::Left: return EPrismMenuKey::Left;
	case EUINavigation::Right: return EPrismMenuKey::Right;
	default: break;
	}
	switch (SlateApp.GetNavigationActionFromKey(KeyEvent))
	{
	case EUINavigationAction::Accept: return EPrismMenuKey::Accept;
	case EUINavigationAction::Back: return EPrismMenuKey::Back;
	default: return EPrismMenuKey::None;
	}
}

bool FPrismMenuHighlight::IsGamepadAccept(const UUserWidget& Menu)
{
	const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(Menu.GetOwningLocalPlayer());
	return Input && Input->GetIsGamepadSimulatedClick();
}
