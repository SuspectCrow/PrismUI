#pragma once

#include "CoreMinimal.h"
#include "Input/UIActionBindingHandle.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PrismUIActions.generated.h"

class UCommonUserWidget;
class UInputAction;

DECLARE_DYNAMIC_DELEGATE(FPrismUIActionEvent);

/**
 * Blueprint nodes for a screen's own input actions: "Delete" on a save slot, "Details" on an item. CommonUI routes
 * them only to the screen in front, and a Prism Action Bar lists them with their keys.
 */
UCLASS()
class PRISMUI_API UPrismUIActions : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Makes Widget answer an Input Action while it is part of the active screen: On Triggered runs when the action's
	 * key is pressed (held for its Hold trigger's time, when the action has one), or when its action bar entry is
	 * clicked. The action's keys come from the player's mapping contexts, so map it in one the player has (the UI
	 * Mapping Context of Project Settings > Prism UI, for example). The binding ends with the widget, or with
	 * Unregister Prism UI Action.
	 *
	 * @param Widget          The screen or part of it that owns the action (a Common User Widget or Common Activatable Widget).
	 * @param InputAction     The Enhanced Input action.
	 * @param DisplayName     The name in the action bar. Empty uses the action's Action Description.
	 * @param bShowInActionBar  Whether a Prism Action Bar lists it.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Input", meta = (DefaultToSelf = "Widget", AutoCreateRefTerm = "DisplayName"))
	static FUIActionBindingHandle RegisterPrismUIAction(UCommonUserWidget* Widget, UInputAction* InputAction, const FText& DisplayName,
		bool bShowInActionBar, FPrismUIActionEvent OnTriggered);

	/** Ends an action Register Prism UI Action made. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Input", meta = (DefaultToSelf = "Widget"))
	static void UnregisterPrismUIAction(UCommonUserWidget* Widget, FUIActionBindingHandle Handle);

	/** True while the action is registered. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Input")
	static bool IsPrismUIActionRegistered(FUIActionBindingHandle Handle) { return Handle.IsValid(); }
};
