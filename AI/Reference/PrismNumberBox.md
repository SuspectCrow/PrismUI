# PrismNumberBox

Parent: Widget (engine)

A number the player types or moves with "-" and "+": how many to buy, a field of view, a frame limit. For a value set by feel, such as a volume, use a Prism Slider; for a few named choices a Prism Stepper. Left and right (arrow keys, D-pad, left stick) move the number by a step; up and down move the focus on. Held, a key or a button goes on, and after ten steps in large steps. Page Up and Page Down are a large step, Home and End go to the limits. A click on the number, Enter or a digit starts typing. Enter keeps what was typed, and so does moving the focus away; Escape drops it. A number outside the limits becomes the nearest one. The gamepad does not type: for a long way give it a button of your own, such as "All", that calls Set Value.

## Settings

- `Value: double`: The number. A view model can bind to it both ways.
- `WholeValue: int32`: Value for a view model's Integer field: a field of that type binds both ways here, not to Value, because the engine allows no conversion in a two-way binding.
- `bHasMinValue: bool = true`
- `MinValue: double {if bHasMinValue}`: The lowest number. Off: no end on that side.
- `bHasMaxValue: bool = true`
- `MaxValue: double = 100 {if bHasMaxValue}`: The highest number. Off: no end on that side.
- `StepSize: double = 1 [0..]`: The distance between allowed numbers, which are its multiples and the two limits: with 5 and a lowest number of 1 they are 1, 5, 10... 0 allows every number the Decimals can show.
- `LargeStep: double = 10 [0..]`: After ten steps, holding goes on in steps of this size and stops at its multiples (10, 20, 30). Page Up and Page Down use it too. 0: holding keeps its step.
- `bShowButtons: bool = true`: The "-" and "+" beside the number, for the mouse. They never take the focus.
- `Decimals: int32 [0..6]`: Digits after the point, always shown. 0 is a whole number, and no point can be typed.
- `bUseGrouping: bool = true`: Writes the thousands separator of the player's language: 12,500.
- `ValueFormat: Text = "{Value}"`: The text around the number, which stands in as {Value}: "{Value}%", "{Value} gold". It is gone while typing.
- `Style: PrismNumberBoxStyle`: A shared design. When set, it is used instead of the Look below.
- `StyleName: Name {if Style == nullptr}`: A style the theme has by this name (its Styles list), so another theme can give the box another design. None, or a name the theme does not have: the theme's NumberBox.Default while the Look below is unchanged, or else the Look. Not used while a Style is set.
- `Look: PrismNumberBoxLook {if Style == nullptr}`: This box's own design. Used when no Style asset is set.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Events

- `OnValueChanged(Value: double)`: The player moved the number or typed another one. While something is held it fires for every step.
- `OnValueCommitted(Value: double)`: The player is done with a change: let go of what was held, or ended typing. For what is expensive to apply.

## Functions

- `GetValueText() -> Text`: The number as the box shows it, in its Value Format.
- `GetWholeValue() -> int32`: The number without its digits after the point.
- `SetRange(InMinValue: double, InMaxValue: double)`: Sets both limits and turns them on: how many the player can pay for, for example. The number moves inside them.
- `SetSteps(InStepSize: double, InLargeStep: double)`: Sets Step Size and Large Step.
- `SetStyle(InStyle: PrismNumberBoxStyle)`: Uses a style asset for the box's design. Null returns to the Style Name or the Look.
- `SetStyleName(InName: Name)`: Uses the style the theme has by this name. None returns to the Look.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetValue(InValue: double)`: Sets the number from code, inside the limits and on a step. On Value Changed does not fire.
- `SetValueFormat(Format: Text, InDecimals: int32, bInUseGrouping: bool)`: How the number is written: the text around it ("{Value}%"), the digits after the point and the thousands separators.
- `SetWholeValue(InValue: int32)`: Sets the number from code, as Set Value does. The whole number it already has changes nothing, so digits after the point stay.
- `GetValue() -> double`, `SetLook(InLook: PrismNumberBoxLook)`, `SetShowButtons(bInShow: bool)`
