# PrismButtonStyle

Parent: PrismStyleAsset (its page has the inherited settings)

Everything that makes up a button's design: its looks per state, its label's text style and its measurements.

## Settings

- `Look: PrismInteractiveLook`
- `bSetSize: bool = true`: Whether the style also chooses the size: the label's text style, the icon size, the padding and the minimum height. Off: each button's own Size does, so one style serves small and large buttons.
- `LabelTypography: Name = Label.Medium {if bSetSize}`: Text style of the label.
- `IconSize: PrismScalar {if bSetSize}`: Height of the button's leading and trailing icons. Usually an Icon.* token.
- `IconSpacing: PrismScalar`: Space between an icon and the label, in a button without a Blueprint.
- `bHoldFillUsesContentColor: bool = true`: The fill of a held button (Requires Hold) takes the label's colour, which follows the button's states. Off: Hold Fill Color.
- `HoldFillColor: PrismColor {if !bHoldFillUsesContentColor}`
- `HoldFillOpacity: float = 0.25 [0..1]`: Share of its colour's strength the fill is drawn with. The label is drawn over it, so a strong fill hides it.
- `bSetSounds: bool`: Whether the style also chooses the sounds. Off: each button keeps its own, so a Back button can sound like one.
- `Sounds: PrismButtonSounds {if bSetSounds}`
- `bSetContentAlignment: bool`
- `ContentAlignment: EPrismContentAlignment(Left|Center|Right) = Left {if bSetContentAlignment}`: Where the icons and the label stand in a wide button. Off: each button's own Content Alignment decides.
- `Padding: Margin {if bSetSize}`: Space between the button's edge and its content.
- `PaddingTokens: PrismSideTokens {if bSetSize}`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinHeight: PrismScalar {if bSetSize}`: The button is at least this tall. Usually a Control.Height.* token.
- `MinWidth: float [0..]`
