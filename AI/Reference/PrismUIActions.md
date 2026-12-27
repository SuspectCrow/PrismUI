# PrismUIActions

Parent: BlueprintFunctionLibrary (engine)

Blueprint nodes for a screen's own input actions: "Delete" on a save slot, "Details" on an item. CommonUI routes them only to the screen in front, and a Prism Action Bar lists them with their keys.

## Functions

- `IsPrismUIActionRegistered(Handle: UIActionBindingHandle) -> bool`: True while the action is registered.
- `RegisterPrismUIAction(Widget: CommonUserWidget, InputAction: InputAction, DisplayName: Text, bShowInActionBar: bool, OnTriggered: PrismUIActionEvent) -> UIActionBindingHandle`: Makes Widget answer an Input Action while it is part of the active screen: On Triggered runs when the action's key is pressed (held for its Hold trigger's time, when the action has one), or when its action bar entry is clicked. The action's keys come from the player's mapping contexts, so map it in one the player has (the UI Mapping Context of Project Settings > Prism UI, for example). The binding ends with the widget, or with Unregister Prism UI Action. @param Widget The screen or part of it that owns the action (a Common User Widget or Common Activatable Widget). @param InputAction The Enhanced Input action. @param DisplayName The name in the action bar. Empty uses the action's Action Description. @param bShowInActionBar Whether a Prism Action Bar lists it.
- `UnregisterPrismUIAction(Widget: CommonUserWidget, Handle: UIActionBindingHandle)`: Ends an action Register Prism UI Action made.
