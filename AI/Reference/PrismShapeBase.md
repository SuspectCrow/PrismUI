# PrismShapeBase

Parent: ContentWidget (engine)

What every shape widget shares: one optional child, padding and alignment for it, size limits, a theme override and the Slate widget's lifetime. Subclasses decide what is drawn (ApplyAppearance).

## Settings

- `ContentPadding: Margin`: Space between the shape's edge and its child.
- `ContentPaddingTokens: PrismSideTokens`: A theme number token for each side of Content Padding. It comes before the number; a side with None keeps its number.
- `ContentHorizontalAlignment: EHorizontalAlignment(HAlign_Fill|HAlign_Left|HAlign_Center|HAlign_Right) = HAlign_Fill`
- `ContentVerticalAlignment: EVerticalAlignment(VAlign_Fill|VAlign_Top|VAlign_Center|VAlign_Bottom) = VAlign_Fill`
- `Size: PrismSizeConstraints`: Size limits, so no Size Box is needed around this widget.
- `ThemeOverride: PrismTheme`: A theme for this widget and everything inside it. Empty follows the surrounding theme.
- `bPixelSnapping: bool = true`: Rounds the position to whole pixels so thin strokes stay crisp. Turn off for shapes that move smoothly.

## Functions

- `SetContentPadding(InPadding: Margin)`: Space between the shape's edge and its child, on every side: the sides' tokens are let go.
- `SetContentPaddingTokens(InTokens: PrismSideTokens)`: A theme number for each side of the content padding. A side with None keeps its number.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget and everything inside it. Null follows the surrounding theme again.
- `SetContentAlignment(InHorizontalAlignment: EHorizontalAlignment(HAlign_Fill|HAlign_Left|HAlign_Center|HAlign_Right), InVerticalAlignment: EVerticalAlignment(VAlign_Fill|VAlign_Top|VAlign_Center|VAlign_Bottom))`, `SetSizeConstraints(InSize: PrismSizeConstraints)`
