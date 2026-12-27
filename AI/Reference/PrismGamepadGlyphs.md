# PrismGamepadGlyphs

The glyphs of one family of gamepads (PlayStation, Switch...), used when CommonUI reports one of its names.

## Settings

- `GamepadNames: Array<Name>`: The gamepad names this set is for: the Gamepad Name of CommonUI's controller data (Project Settings > Common Input > Platform Input > Controller Data). Without controller data for a pad, CommonUI reports a generic name and the Gamepad list is used.
- `Keys: Map<Key, PrismKeyGlyph>`: Keys this family names or draws differently; any other gamepad key falls back to the Gamepad list.
