# PrismKeyGlyphs

Parent: DataAsset (engine)

What each key is called on a Prism Key Hint: short names for the keyboard and mouse ("Esc", "LMB"), for gamepads in general ("A", "LB") and for gamepad families that name buttons their own way (PlayStation's cross and circle). A key can have an icon, shown in place of its name. A key in no list shows the engine's short name. Pick the game's asset in Project Settings > Prism UI > Key Glyphs; without one, the defaults of this class are used, which have no icons.

## Settings

- `KeyboardAndMouse: Map<Key, PrismKeyGlyph>`
- `Gamepad: Map<Key, PrismKeyGlyph>`: Gamepad keys for any gamepad: the names on an Xbox-style pad by default.
- `GamepadFamilies: Array<PrismGamepadGlyphs>`

## Functions

- `GetKeyIcon(Key: Key, GamepadName: Name) -> Soft<Object>`: The icon for a key, from the same entry as its text. Null when that entry has none, or the key is in no list.
- `GetKeyText(Key: Key, GamepadName: Name) -> Text`: The text for a key. A gamepad key is looked up in the family of Gamepad Name first, then in the Gamepad list; any other key in the Keyboard and Mouse list. A key in no list gives the engine's short name.
