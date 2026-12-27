# PrismInteractiveLook

The looks of an interactive widget: one resting look and what each state changes. States stack in a fixed order, later ones winning where they override the same thing: Normal, Selected, Error, Loading, Hovered, Pressed, Focused, Disabled. A disabled widget ignores hover and press. Colour adjustments are the exception: those of all active states combine. Buttons, input frames, list rows, tabs, radio entries and check boxes all use this one struct.

## Settings

- `Normal: PrismLook`
- `Hovered: PrismLookOverride`
- `Pressed: PrismLookOverride`
- `Focused: PrismLookOverride`: Keyboard or gamepad focus. Usually an added stroke (a focus ring), so it combines with every other state.
- `Selected: PrismLookOverride`
- `Disabled: PrismLookOverride`
- `Error: PrismLookOverride`
- `Loading: PrismLookOverride`
- `Transition: PrismTransition`: How the widget moves from one state's look to the next.
