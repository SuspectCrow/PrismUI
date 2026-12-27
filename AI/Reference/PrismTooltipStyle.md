# PrismTooltipStyle

Parent: PrismStyleAsset (its page has the inherited settings)

The design of a Prism Tooltip: its panel, its texts and an arrow that points at the widget it belongs to. A new one looks like the built-in tooltip. In a Blueprint made from Prism Tooltip it styles the parts it knows by name: "TooltipPanel" (a Prism Shape), "TitleText", "BodyText" and "HintText" (Prism Text) and "IconImage" (an Image).

## Settings

- `Panel: PrismShapeAppearance`
- `Padding: Margin`: Space between the panel's edge and what is in it.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MaxTextWidth: float = 320 [0..]`: The body wraps at this width. A shorter text makes a narrower tooltip.
- `bShowArrow: bool`: Draws a triangle on the panel's edge that points at the widget. Not on a tooltip that follows the pointer.
- `ArrowLength: float = 6 [0..] {if bShowArrow}`: How far the arrow reaches out of the panel. The tooltip's Offset starts at its tip.
- `ArrowWidth: float = 12 [0..] {if bShowArrow}`: Width of the arrow where it leaves the panel. Its colours are those of the panel's first fill and first stroke.
- `TitleTypography: Name = Label.Medium`
- `TitleColor: PrismColor`
- `BodyTypography: Name = Body.Small`
- `BodyColor: PrismColor`
- `HintTypography: Name = Caption`
- `HintColor: PrismColor`
- `IconSize: float = 20 [0..]`: Width and height of the icon.
- `IconSpacing: float = 8 [0..]`: Space between the icon and the texts, in a tooltip without a Blueprint.
