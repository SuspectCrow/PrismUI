# PrismShowDialogAction

Parent: BlueprintAsyncActionBase (engine)

The Show Prism Dialog node: opens a dialog and goes on from On Result when a button is chosen.

## Events

- `OnResult(ButtonId: Name)`: Runs once, with the chosen button's Id.

## Functions

- `ShowPrismDialog(WorldContextObject: Object, Title: Text, Body: Text, Buttons: Array<PrismDialogButton>, DialogClass: Class<PrismDialog>, Stack: CommonActivatableWidgetContainerBase, OwningPlayer: PlayerController, TimeoutSeconds: float, TimeoutButtonId: Name) -> PrismShowDialogAction node "Show Prism Dialog"`: Opens a Prism Dialog and goes on from On Result with the chosen button's Id. @param Title The heading. Empty hides it. @param Body The message, in rich text: theme tags work. Empty hides it. @param Buttons The buttons, in order. Mark one Cancel for Back to choose it, and one Focused for focus to start there. @param DialogClass A Blueprint made from Prism Dialog for a design of your own. Empty uses the ready one. @param Stack A CommonUI stack (or queue) to add the dialog to. Empty puts it on the viewport, above everything else. @param OwningPlayer The player whose input it takes. Empty uses the first local player. @param TimeoutSeconds Above 0, the dialog chooses Timeout Button Id by itself after this many real seconds. Write {Seconds} in the body or in a button's label to show the seconds left: "Revert ({Seconds})". @param TimeoutButtonId The Id of the button chosen when the time runs out. Empty uses the Cancel button.
