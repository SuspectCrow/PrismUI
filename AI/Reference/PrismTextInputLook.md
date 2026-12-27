# PrismTextInputLook

The design of a text input. The frame, the typed text, the hint, the caret, the selection and the error message are styled separately: the hint has its own font and colour instead of being a faded copy of the text.

## Settings

- `Frame: PrismInteractiveLook`: The frame and what hover, focus, error and disabled change about it.
- `Padding: Margin`: Space between the frame's edge and the text.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinHeight: PrismScalar`: The input is at least this tall. Usually a Control.Height.* token.
- `TextTypography: Name = Body.Medium`: Text style of what is typed.
- `TextColor: PrismColor`
- `DisabledTextColor: PrismColor`: Colour of the typed text while the input is disabled.
- `CaretColor: PrismColor`
- `SelectionColor: PrismColor`: Background of selected text.
- `HintTypography: Name`: Text style of the hint. None uses the text's style.
- `HintColor: PrismColor`
- `HintOpacity: PrismScalar`: Multiplies the hint colour's alpha.
- `IconColor: PrismColor`: Colour of the leading icon and the clear button.
- `IconSize: PrismScalar`: Size of the leading icon. The clear button is a glyph in the text's font.
- `IconSpacing: PrismScalar`: Space between an icon and the text.
- `ErrorTypography: Name = Caption`: Text style of the error message under the frame.
- `ErrorColor: PrismColor`
- `ErrorSpacing: PrismScalar`: Space between the frame and the error message.
