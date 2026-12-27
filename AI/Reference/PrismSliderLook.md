# PrismSliderLook

The design of a slider: a track, the filled part of it, and a thumb with looks per state.

## Settings

- `Track: PrismShapeAppearance`
- `Fill: PrismShapeAppearance`: The part of the track between the start of the range and the thumb.
- `DisabledFill: PrismShapeAppearance`: The fill of a disabled slider.
- `bShowChanged: bool`: Shows that the value is not the slider's Default Value: the fill becomes Changed Fill and the thumb takes its Selected state. For a settings screen, where the player looks for what they changed. A slider without a Step Size also stops at its Default Value when it is dragged or stepped past it, so the player can find it again.
- `ChangedFill: PrismShapeAppearance {if bShowChanged}`: The fill while the value is not the Default Value.
- `Thumb: PrismInteractiveLook`: The thumb. Hovered, Pressed (while dragging), Focused and Disabled are the states it shows, and with Show Changed also Selected: the value is not the Default Value.
- `TrackThickness: PrismScalar`: Size of the track across the slider.
- `ThumbSize: Vector2D`
- `ValuePosition: EPrismSliderValuePosition(None|Left|Right|AboveThumb|InsideThumb)`: Where the value is shown. Its wording (decimals, format) is set on each slider, under Value Text.
- `ValueTypography: Name = Body.Medium`
- `ValueColor: PrismColor`
- `ValueDisabledColor: PrismColor`
- `ValueGap: PrismScalar`: Between the value and the slider (or the thumb, Above Thumb).
- `ValueEditBox: PrismShapeAppearance`: Drawn behind the value while it is being typed.
- `ValueEditPadding: PrismPadding`: How far the edit box reaches past the value on each side. It takes no room from the layout.
- `StepSound: Name = Sound.Tick`: The player moves the value by a step (a slider without steps: by its Key Step), at most about 20 times a second. None is silent, for a volume slider that plays a sound of its own.
- `HoverSound: Name = Sound.Hover`: The pointer moves onto the slider, or keys or a gamepad move focus to it.
