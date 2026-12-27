# PrismKeyHint

Parent: UserWidget (engine)

A key on a chip: "Esc", "Enter", "A". Shows one key, or the key of an Input Action for the device the player is using, and changes when they switch between keyboard and gamepad or remap the action. While a hold action is held, a strip fills the chip as far as the hold has come. A key with an icon in the Prism Key Glyphs shows the icon in place of the chip and its text. Use it as it is, or make a Blueprint from it: a Prism Shape "Background", a Prism Text "KeyText", a Prism Shape "HoldFill" and a Prism Icon "KeyIcon" are driven by the look; each is optional. A new Blueprint starts with the ready layout.

## Settings

- `Source: EPrismKeyHintSource(Key|InputAction|Combo) = Key`
- `Key: Key {if Source == EPrismKeyHintSource::Key}`
- `InputAction: InputAction {if Source == EPrismKeyHintSource::InputAction}`
- `Combo: InputChord {if Source == EPrismKeyHintSource::Combo}`
- `Style: PrismKeyHintStyle`: The hint's design as an asset. When set, it replaces the Look below.
- `Look: PrismKeyHintLook {if Style == nullptr}`

## Widgets a Blueprint of it can have, by name

- `Background: PrismShape`
- `KeyText: PrismText`
- `HoldFill: PrismShape`
- `KeyIcon: PrismIcon`: Shows the key's icon, for keys that have one. Without this widget the text shows.
- `Modifiers: HorizontalBox`: Holds the chips of a combo's Ctrl, Shift and Alt. Without this widget a combo is one text on the chip.

## Functions

- `GetDisplayedKey() -> Key`: The key on the chip now; none when the action has no key for the device in use.
- `GetEffectiveLook() -> PrismKeyHintLook`: The look in use: the style asset's, or the widget's own.
- `GetKeyText() -> Text`: The text on the chip now, or the name of the key whose icon shows. A combo's keys in one text ("Ctrl + F").
- `SetCombo(InCombo: InputChord)`: Shows a key with its Ctrl, Shift and Alt, each on a chip of its own.
- `SetHoldProgress(InProgress: float)`: How far a hold has come, 0 to 1. 0 hides the strip.
- `SetInputAction(InInputAction: InputAction)`: Shows the key mapped to an Input Action for the device in use. Null shows nothing.
- `SetKey(InKey: Key)`: Shows one key, whatever device is in use.
- `SetStyle(InStyle: PrismKeyHintStyle)`: Uses a style asset for the hint's design. Null returns to the Look below.
- `GetHoldProgress() -> float`, `GetInputAction() -> InputAction`, `SetLook(InLook: PrismKeyHintLook)`
