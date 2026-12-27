#include "Core/PrismUIActions.h"

#include "CommonUITypes.h"
#include "CommonUserWidget.h"
#include "InputAction.h"
#include "Input/CommonUIInputTypes.h"
#include "PrismUIModule.h"

FUIActionBindingHandle UPrismUIActions::RegisterPrismUIAction(UCommonUserWidget* Widget, UInputAction* InputAction, const FText& DisplayName,
	bool bShowInActionBar, FPrismUIActionEvent OnTriggered)
{
	if (!Widget || !InputAction || !CommonUI::IsEnhancedInputSupportEnabled())
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Input] RegisterPrismUIAction Widget=%s Action=%s Result=%s"), *GetNameSafe(Widget), *GetNameSafe(InputAction),
			!Widget ? TEXT("NoWidget") : !InputAction ? TEXT("NoAction") : TEXT("EnhancedInputSupportOff"));
		return FUIActionBindingHandle();
	}
	FBindUIActionArgs Args(InputAction, bShowInActionBar, FSimpleDelegate::CreateWeakLambda(Widget, [OnTriggered]()
	{
		OnTriggered.ExecuteIfBound();
	}));
	Args.OverrideDisplayName = DisplayName;
	const FUIActionBindingHandle Handle = Widget->RegisterUIActionBinding(Args);
	if (!Handle.IsValid())
	{
		// CommonUI routes input per local player: a widget made without one (a preview, the designer) has no router.
		UE_LOG(LogPrismUI, Warning, TEXT("[Input] RegisterPrismUIAction Widget=%s Action=%s Result=NoActionRouter"), *Widget->GetName(), *InputAction->GetName());
	}
	return Handle;
}

void UPrismUIActions::UnregisterPrismUIAction(UCommonUserWidget* Widget, FUIActionBindingHandle Handle)
{
	if (Widget)
	{
		Widget->RemoveActionBinding(Handle);
	}
	Handle.Unregister();
}
