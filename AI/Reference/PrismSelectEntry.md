# PrismSelectEntry

Parent: UserWidget (engine)

The row a Prism Select shows for an item when no Entry Class is set: the item's text and a check mark while the item is selected. It lights up while it is the dropdown's highlight; the pointer, the keys and the gamepad all move that one highlight. To design rows of your own, make a widget Blueprint that implements User Object List Entry and set it as the select's Entry Class; "Find Select For Entry" gives such a row its select.

## Widgets a Blueprint of it can have, by name

- `Background: PrismStateShape`
- `Label: PrismText`
- `CheckMark: PrismIndicator`
