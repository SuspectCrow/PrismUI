# PrismKeyHintLook

The design of a Prism Key Hint: the chip, the key's text in it and the strip that fills while a key is held.

## Settings

- `Chip: PrismShapeAppearance`: The chip behind the key's text.
- `Padding: Margin`: Space between the chip's edge and the text.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinSize: Vector2D [0..]`: The chip is at least this wide and tall, so one-letter keys make a square, not a sliver. 0 leaves it to the text.
- `Typography: Name = Label.Small`
- `TextColor: PrismColor`
- `IconSize: PrismScalar`: Height of a key's icon, for keys that have one in the Prism Key Glyphs.
- `IconColor: PrismColor`: Multiplied with the icon's colours. Key icons are mostly white shapes, so the text's colour keeps them readable on dark and light themes; use white for icons with colours of their own.
- `ChipSeparator: Text = "+"`: Between the chips of a combo, in the chip's text style: "Ctrl" + "H". Empty leaves only the space.
- `ChipSpacing: float = 4 [0..]`: Space between the chips of a combo, and around the separator.
- `HoldFill: PrismShapeAppearance`: Fills the chip from the left while a hold action is held, as far as the hold has come.
