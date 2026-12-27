#include "Core/PrismFocusVisibility.h"

#include "CommonInputSubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"

TOptional<EFocusCause> PrismFocusVisibility::FindCause(const TSharedPtr<const SWidget>& Widget)
{
	TOptional<EFocusCause> Cause;
	if (!Widget.IsValid() || !FSlateApplication::IsInitialized())
	{
		return Cause;
	}
	FSlateApplication::Get().ForEachUser([&Widget, &Cause](FSlateUser& User)
	{
		if (Cause.IsSet() || !User.IsWidgetInFocusPath(Widget))
		{
			return;
		}
		// The focused widget is often a child (CommonUI's inner button), and only it carries the cause.
		Cause = User.HasFocus(User.GetFocusedWidget());
	});
	return Cause;
}

bool PrismFocusVisibility::ShouldShow(EFocusCause Cause, ECommonInputType InputType)
{
	switch (Cause)
	{
	case EFocusCause::Navigation:
		return true;
	case EFocusCause::Mouse:
	case EFocusCause::Cleared:
		return false;
	default:
		return InputType == ECommonInputType::Gamepad;
	}
}

bool PrismFocusVisibility::ShouldShow(EFocusCause Cause, const ULocalPlayer* Player)
{
	return ShouldShow(Cause, GetInputType(Player));
}

ECommonInputType PrismFocusVisibility::GetInputType(const ULocalPlayer* Player)
{
	const UCommonInputSubsystem* Input = Player ? UCommonInputSubsystem::Get(Player) : nullptr;
	return Input ? Input->GetCurrentInputType() : ECommonInputType::MouseAndKeyboard;
}
