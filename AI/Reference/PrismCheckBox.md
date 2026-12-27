# PrismCheckBox

Parent: PrismIndicatorButton (its page has the inherited settings)

A check box: an independent on/off choice. Each click toggles it.

## Settings

- `bChecked: bool`: Whether it is on. A view model can bind to it both ways. It follows CommonUI's selected state, which has no property of its own to bind to.

## Events

- `OnCheckStateChanged(bIsChecked: bool)`: The state changed, by a click or from code.

## Functions

- `SetIsChecked(bInIsChecked: bool)`: Sets the state from code. On Check State Changed fires when the state really changes.
- `IsChecked() -> bool`
