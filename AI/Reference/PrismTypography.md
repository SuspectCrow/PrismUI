# PrismTypography

A text style: Heading.Large, Body.Medium, Label.Small... Sizes are in pixels at 100% scale, the unit Figma shows, whatever the project's font DPI setting is.

## Settings

- `FontFamily: Name = Primary`: Font family token of the theme.
- `Typeface: Name = Regular`: Typeface inside the font asset: Regular, Medium, Bold... This is how font weight is chosen.
- `Size: float = 16 [1..]`: Font size in pixels.
- `LineHeightUnit: EPrismLineHeightUnit(Auto|Pixels|Percent) = Auto`
- `LineHeight: float [0..] {if LineHeightUnit != EPrismLineHeightUnit::Auto}`: Line height in pixels or percent of the font size, depending on the unit.
- `LetterSpacingUnit: EPrismLetterSpacingUnit(Pixels|Percent) = Percent`
- `LetterSpacing: float`: Extra space between letters, in pixels or percent of the font size.
- `bHasColor: bool`
- `Color: PrismColor {if bHasColor}`: Text colour of the style. Without it the text widget's own colour is used.
- `Transform: ETextTransformPolicy(None|ToLower|ToUpper)`
