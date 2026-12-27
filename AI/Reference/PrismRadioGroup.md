# PrismRadioGroup

Parent: StackBox (engine)

A row or column of options of which one is selected. Every CommonUI button placed in it becomes an option: Prism Radio Buttons, Prism Buttons (a segmented control), or a Blueprint of your own with any layout inside. Other widgets (a heading, a divider) can sit between the options and are left alone. Options can be placed in the designer or added and removed while the game runs. The selection rules are CommonUI's button group, which this widget owns: selecting one option deselects the rest. Indices count options only, in the order they appear.

## Settings

- `EntryClass: Class<CommonButtonBase>`: The widget class Add Option creates. Any CommonUI button; a Prism Radio Button when empty.
- `bSelectionRequired: bool`: One option is always selected: the first one to begin with, and the selected one cannot be clicked off.
- `DefaultSelectedIndex: int32 = -1 [-1..]`: The option selected when the group is built. -1 selects none.
- `SelectedIndex: int32 = -1`: The selected option's index, or -1. A view model can bind to it both ways.

## Events

- `OnSelectionChanged(SelectedIndex: int32, SelectedButton: CommonButtonBase)`: The selection changed. Index -1 and no button mean the selection was cleared.

## Functions

- `AddOption(Label: Text) -> CommonButtonBase`: Adds an option made from Entry Class. When the entry is a Prism Radio Button, Check Box or Button, the label is set on it; other classes ignore the label.
- `ClearOptions()`: Removes every option. Widgets that are not options stay.
- `GetButtonGroup() -> CommonButtonGroupBase`: The CommonUI group behind this widget, for its other events (hovered, clicked, double-clicked).
- `GetSelectedIndex() -> int32`: The selected option's index, or -1 when nothing is selected.
- `RemoveOptionAt(Index: int32)`: Removes the option at an index. If it was selected and a selection is required, the first option takes over.
- `SetSelectedIndex(Index: int32)`: Selects an option. -1 clears the selection (ignored while a selection is required).
- `ClearSelection()`, `GetOptionAt(Index: int32) -> CommonButtonBase`, `GetOptionCount() -> int32`, `GetSelectedOption() -> CommonButtonBase`, `SetSelectionRequired(bInSelectionRequired: bool)`
