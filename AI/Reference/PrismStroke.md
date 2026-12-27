# PrismStroke

One stroke of a shape. A shape can have several, each with its own alignment, thickness and colour.

## Settings

- `bVisible: bool = true`
- `Alignment: EPrismStrokeAlignment(Inside|Center|Outside) = Inside`: Inside, centred on, or outside the shape's edge.
- `Width: PrismScalar {if !bPerSideWidth}`: Thickness of every side.
- `bPerSideWidth: bool`
- `SideWidths: Margin {if bPerSideWidth}`: Thickness of each side. A side with 0 is not drawn.
- `SideWidthTokens: PrismSideTokens {if bPerSideWidth}`: A theme number token for a side (for example Border.Thick), used instead of its number in Side Widths.
- `bDashed: bool {if !bPerSideWidth}`: Breaks the stroke into dashes. Only for a stroke with one Width for all sides.
- `Dash: float = 8 [0..] {if bDashed && !bPerSideWidth}`: Length of a dash. 0 with Round Caps gives dots.
- `Gap: float = 6 [0..] {if bDashed && !bPerSideWidth}`: Length of the space between two dashes. Dash and Gap stretch a little together, so that a whole number fits.
- `bRoundCaps: bool {if bDashed && !bPerSideWidth}`: Rounds the ends of the dashes. As in Figma the rounding lies past the dash, so it takes one Width of each gap.
- `Paint: PrismFill {if !bPerSideColor}`: Colour or gradient of the stroke.
- `bPerSideColor: bool`
- `LeftColor: PrismColor {if bPerSideColor}`
- `TopColor: PrismColor {if bPerSideColor}`
- `RightColor: PrismColor {if bPerSideColor}`
- `BottomColor: PrismColor {if bPerSideColor}`
- `Opacity: float = 1 [0..1]`: Multiplies the alpha of the whole stroke.
