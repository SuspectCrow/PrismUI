# PrismKeySelectorLook

The design of a Prism Key Selector: a button around a key chip. While the selector waits for a key, the button shows its Selected state and the chip's strip shows the time left.

## Settings

- `Button: PrismInteractiveLook`: The button around the chip, state by state. Selected is the look while waiting for a key.
- `Padding: Margin`: Space between the button's edge and the chip.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinWidth: float = 120 [0..]`: The button is at least this wide, so a row of selectors lines up whatever their keys. 0 leaves it to the chip.
- `Chip: PrismKeyHintLook`: The chip with the key's name. Its Hold Fill is the strip that empties as the time to press a key runs out.
- `bChipPerKey: bool`: A combo has a chip per key ("Ctrl" + "H"), so its keys can show their icons. The chip's Combo settings space them. Off: one chip with the whole combo.
- `ComboSeparator: Text = " + "`: Between the parts of a combo on one chip: "Ctrl + Shift + H".
- `SelectedSound: Name = Sound.Toggle`: A key is chosen. None is silent, as for each of these.
- `RefusedSound: Name = Sound.Error`: A key that cannot be chosen is pressed: a blocked one, or one of the other device.
- `CancelledSound: Name = Sound.Back`: The wait ends without a key: a cancel key, or no time left.
