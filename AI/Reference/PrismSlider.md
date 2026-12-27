# PrismSlider

Parent: Widget (engine)

A slider with an independent track, fill and thumb. The value runs from Min Value to Max Value, optionally in steps. It is moved by dragging, by clicking on the track, with the arrow keys and with the gamepad's directions. A Reset Action puts it back to Default Value. Accept (the gamepad's, or Enter) switches the value keys off and on: with them off, left and right navigate past the slider. Focus arrives with them on. CommonUI sends the gamepad's accept as a click on the slider's centre; the slider takes that click as accept, so the value does not jump to the middle. The look's Value Position shows the value. With Allow Text Entry on, Enter (instead of accept) or a click on the value lets the user type it: Enter keeps it, Escape drops it, moving focus away keeps it. The gamepad does not type.

## Settings

- `Style: PrismSliderStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismSliderLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `Value: float`: Between Min Value and Max Value. A view model can bind to it both ways.
- `MinValue: float`
- `MaxValue: float = 1`
- `StepSize: float [0..]`: The distance between allowed values. 0 allows every value.
- `DefaultValue: float`: The value Reset To Default and the Reset Action go back to, and the one Show Changed compares with.
- `ResetAction: InputAction`: While the slider has focus, this action puts the value back to Default Value; for example the gamepad's left face button. Its keys are the ones the player's Enhanced Input mapping contexts give it. Empty: no reset key.
- `KeyStep: float = 0.05 [0.001..1]`: How far one key or gamepad press moves a slider that has no step, as a share of the range.
- `bBackEndsAdjusting: bool = true`: Back (Escape, the gamepad's right face button) first switches the value keys off, so left and right can move on to a widget beside the slider, and reaches the screen on the next press. Turn it off where nothing is beside the slider, as in a column of settings: the screen then gets Back at once.
- `bAllowTextEntry: bool`: Lets the user type the value: Enter while the slider has focus, or a click on the value. Needs a Value Position.
- `ValueDecimals: int32 = 2 [0..6]`: Digits after the decimal point.
- `ValueMultiplier: float = 1`: Shown value = value x this: 100 shows a 0..1 slider as 0..100. Typed values are divided back.
- `ValueFormat: Text = "{Value}"`: The text around the number, which stands in as {Value}: "{Value}%", "{Value} dB". Empty shows the number alone.
- `Orientation: EOrientation(Orient_Horizontal|Orient_Vertical) = Orient_Horizontal`
- `Length: float = 200 [0..]`: The length the slider asks for along its axis. A Fill slot stretches it.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Events

- `OnValueChanged(Value: float)`: The user moved the value: a drag, a click on the track, a key or the gamepad.
- `OnDragStarted()`: The user pressed the slider. Apply expensive changes on Drag Ended instead of on every value.
- `OnDragEnded()`

## Functions

- `GetNormalizedValue() -> float`: The value as a share of the range, 0 to 1.
- `GetValueText() -> Text`: The value as the slider shows it: times Value Multiplier, with Value Decimals, inside Value Format.
- `IsChangedFromDefault() -> bool`: Whether the value is another one than Default Value.
- `ResetToDefault()`: Puts the value back to Default Value, as the user would: On Value Changed fires when the value changes.
- `SetBackEndsAdjusting(bInBackEndsAdjusting: bool)`: Sets Back Ends Adjusting.
- `SetDefaultValue(InDefaultValue: float)`: The value Reset To Default and the Reset Action go back to. The value itself stays as it is.
- `SetStepSize(InStepSize: float)`: The distance between allowed values. 0 allows every value.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetValue(InValue: float)`: Sets the value from code, clamped to the range and snapped to the step. On Value Changed does not fire.
- `SetValueTextFormat(Format: Text, Multiplier: float, Decimals: int32)`: How the value is written: shown number = value x Multiplier, with these decimals, inside Format ("{Value}%").
- `GetValue() -> float`, `SetLook(InLook: PrismSliderLook)`, `SetRange(InMinValue: float, InMaxValue: float)`, `SetStyle(InStyle: PrismSliderStyle)`
