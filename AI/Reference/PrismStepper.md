# PrismStepper

Parent: PrismButtonBase (its page has the inherited settings)

Picks one of a few options by stepping through them: "< Medium >". Left and right (arrow keys, D-pad, left stick) change the value, up and down move focus on, and the mouse clicks the arrows. For a quality setting, a language, a difficulty. Many options are a Prism Select's job, a number is a Prism Slider's. Options work as in Prism Select: they are objects, so an option can carry anything, and Add Option makes simple labelled ones. The value keeps the width of the widest option, so the arrows do not move under the pointer. One press is one step, however long it is held. At the ends the arrow is faded and stepping stops, unless Wrap Around is on. Use it as it is, or make a Blueprint from it: a Prism State Shape "Background", a Prism Stepper Arrow or Prism Button "PreviousButton" and "NextButton", a Prism Text "ValueText" and Prism Stepper Pips "Pips". Each is optional.

## Settings

- `DefaultOptions: Array<Text>`: Options to start with, as labels. More can be added at run time.
- `DefaultSelectedIndex: int32 [-1..]`: The default option selected at the start. -1 selects none.
- `SelectedIndex: int32 = -1`: Index of the selected option, or -1. A view model can bind to it both ways.
- `bWrapAround: bool`: Stepping past the last option goes on with the first one, and the other way round.
- `Placeholder: Text`: Shown while nothing is selected, such as "Custom" for a preset the player's own settings do not match.
- `PrismStyle: PrismStepperStyle`: The stepper's design as an asset. When set, it replaces the Look below.
- `Look: PrismStepperLook {if PrismStyle == nullptr}`

## Widgets a Blueprint of it can have, by name

- `Background: PrismStateShape`
- `PreviousButton: PrismButtonBase`
- `NextButton: PrismButtonBase`
- `ValueText: PrismText`
- `Pips: PrismStepperPips`: One dot per option. Without this widget there are no dots.

## Events

- `OnSelectionChanged(SelectedIndex: int32, SelectedItem: Object)`: Another option was selected, by the player or from code. Index -1 and no item mean nothing is selected.

## Functions

- `AddOption(Label: Text, Value: Name) -> PrismSelectOption`: Adds a simple labelled option and returns it.
- `FindOption(Value: Name) -> PrismSelectOption`: The option whose Value matches, among options made with Add Option.
- `GetDisplayText() -> Text`: What the stepper shows: the selected option's text, or the placeholder.
- `GetEffectiveLook() -> PrismStepperLook`: The look in use: the style asset's, or the widget's own.
- `GetItemText(Item: Object) -> Text`: The text an option is shown by. A Prism Select Option gives its label; other objects give their name. Override it in a Blueprint of this class for options of your own.
- `GetSelectedIndex() -> int32`: Index of the selected option, or -1.
- `SelectNext() -> bool`: One step to the right, as the player's press does. Returns false when there is nothing further.
- `SelectPrevious() -> bool`: One step to the left, as the player's press does. Returns false when there is nothing further.
- `SetItems(InItems: Array<Object>)`: Replaces all options. The selected one stays selected when it is in the new list.
- `SetPlaceholder(InPlaceholder: Text)`: The text shown while nothing is selected: "Custom" for a quality made of single choices.
- `SetPrismStyle(InStyle: PrismStepperStyle)`: Uses a style asset for the stepper's design. Null returns to the Look below.
- `SetSelectedIndex(Index: int32)`: Selects an option by its index. -1 selects none, which shows the placeholder. (Clear Selection is CommonUI's and is about the button, not its value.)
- `SetSelectedItem(Item: Object)`: Selects an option. Null clears the selection.
- `AddItem(Item: Object)`, `ClearItems()`, `GetItemAt(Index: int32) -> Object`, `GetItemCount() -> int32`, `GetSelectedItem() -> Object`, `RemoveItem(Item: Object)`, `SetLook(InLook: PrismStepperLook)`, `SetWrapAround(bInWrapAround: bool)`
