# PrismStepperLook

The design of a Prism Stepper: the field around the value, the two arrows and the position dots.

## Settings

- `Field: PrismInteractiveLook`: The field around the value, and what focus and disabled change about it. It takes no clicks: the arrows do.
- `Padding: Margin`: Space between the field's edge and the arrows.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinHeight: PrismScalar`: The field is at least this tall. Usually a Control.Height.* token.
- `Typography: Name = Body.Medium`: Text style of the value.
- `PlaceholderColor: PrismColor`: Colour of the placeholder, shown while nothing is selected.
- `ValueSpacing: float = 8 [0..]`: Space between the value and the arrow on each side, in a stepper without a Blueprint.
- `Arrow: PrismInteractiveLook`: An arrow button. Disabled is the look of an arrow that has nothing left on its side.
- `ArrowSize: float = 32 [0..]`: Width and height of an arrow button.
- `ArrowHeadSize: PrismScalar`: Width and height of the arrow head inside its button.
- `PipSize: float = 4 [0..]`: Width and height of a position dot. 0 shows no dots.
- `PipSpacing: float = 4 [0..]`: Space between two dots. They move closer when they do not all fit.
- `PipColor: PrismColor`
- `SelectedPipColor: PrismColor`: The dot of the selected option.
- `DisabledPipOpacity: PrismScalar`: Share of their colours' strength the dots of a disabled stepper are drawn with, 0 to 1.
- `StepSound: Name = Sound.Tick`: The value steps to another option. None is silent.
