# PrismShowConfirmAction

Parent: BlueprintAsyncActionBase (engine)

The Show Prism Confirm node: a yes / no question that goes on from Yes or from No.

## Events

- `Yes()`
- `No()`

## Functions

- `ShowPrismConfirm(WorldContextObject: Object, Title: Text, Body: Text, YesLabel: Text, NoLabel: Text, DialogClass: Class<PrismDialog>, Stack: CommonActivatableWidgetContainerBase, OwningPlayer: PlayerController) -> PrismShowConfirmAction node "Show Prism Confirm"`: Asks a yes / no question in a Prism Dialog. Yes is the Primary button and has focus; No is the Cancel button, so Back answers No. @param Title The question. Empty hides it. @param Body More about it, in rich text. Empty hides it. @param YesLabel The Yes button's text. Empty says "Yes". @param NoLabel The No button's text. Empty says "No". @param DialogClass A Blueprint made from Prism Dialog for a design of your own. Empty uses the ready one. @param Stack A CommonUI stack (or queue) to add the dialog to. Empty puts it on the viewport. @param OwningPlayer The player whose input it takes. Empty uses the first local player.
