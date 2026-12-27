# PrismDialogButton

One button of a Prism Dialog.

## Settings

- `Id: Name`: What the dialog returns when this button is chosen.
- `Label: Text`: In a dialog with a countdown, "{Seconds}" shows the seconds left: "Revert ({Seconds})".
- `Variant: EPrismButtonVariant(Primary|Secondary|Outline|Ghost|Danger|Tab) = Secondary`: The Prism Button design: Primary for the main answer, Danger for one that destroys or loses something.
- `VariantName: Name`: A button style the theme has by this name, in place of the Variant's look.
- `bCancel: bool`: Back (the gamepad's B / circle, or Escape) chooses this button. Without one, Back does nothing in the dialog.
- `bFocused: bool`: Focus starts here. Without one, it starts on the first Primary button, or else on the first button.
