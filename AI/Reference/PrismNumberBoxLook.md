# PrismNumberBoxLook

The design of a Prism Number Box: the frame, the number and the "-" and "+" buttons.

## Settings

- `Frame: PrismInteractiveLook`: The frame around it all, and what hover, focus and disabled change about it. It is focused while the number is typed.
- `Padding: Margin`: Space between the frame's edge and what is inside.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinHeight: PrismScalar`: The box is at least this tall. Usually a Control.Height.* token.
- `MinWidth: float = 180 [0..]`: The box is at least this wide. It grows for a number that needs more.
- `Typography: Name = Body.Medium`: Text style of the number.
- `TextColor: PrismColor`
- `DisabledTextColor: PrismColor`: Colour of the number while the box is disabled.
- `CaretColor: PrismColor`
- `SelectionColor: PrismColor`: Background of selected digits while typing.
- `NumberSpacing: PrismScalar`: Space between the number and the buttons, or the frame's padding without buttons.
- `Button: PrismInteractiveLook`: The "-" and "+" buttons. Disabled is the look of one that has nothing left on its side.
- `ButtonSize: float = 32 [0..]`: Width and height of a button.
- `SignSize: float = 12 [0..]`: Width of the "-" and "+" signs.
- `SignThickness: float = 2 [0..]`: Thickness of the signs' lines.
- `StepSound: Name = Sound.Tick`: The player moves the number a step. None is silent.
- `HoverSound: Name = Sound.Hover`: The pointer moves onto the box, or keys or a gamepad move focus to it.
