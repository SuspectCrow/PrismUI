# PrismProgressBarLook

The design of a progress bar. Track, fill and buffer are three separate shapes, each with its own fills, radii, strokes and shadows; thickness and padding are plain numbers.

## Settings

- `Track: PrismShapeAppearance`: The background the fill moves in.
- `Fill: PrismShapeAppearance`: The part that shows the value.
- `Buffer: PrismShapeAppearance`: A second, usually fainter fill behind the main one: loaded-but-not-played, or pending damage.
- `Thickness: PrismScalar`: Size across the bar, or across the ring's line.
- `FillPadding: Margin`: Space between the track's edge and the fill, on each side. On a ring Top is its outside and Bottom its inside.
- `FillPaddingTokens: PrismSideTokens`: A theme number token for each side of Fill Padding. It comes before the number; a side with None keeps its number.
- `SegmentGap: float = 4 [0..]`: Space between the pieces of a segmented bar.
- `ValueTransition: PrismTransition`: How the fill moves to a new value.
- `MarqueeFraction: float = 0.3 [0.05..1]`: Indeterminate mode: the moving piece's share of the bar.
- `MarqueeDuration: float = 1.2 [0.05..]`: Indeterminate mode: seconds for one trip from end to end, or for one turn of a ring.
