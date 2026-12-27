# PrismLayeredBarLook

The design of a layered bar: a track and the layers drawn inside it, bottom to top.

## Settings

- `Track: PrismShapeAppearance`: The background the layers are drawn in.
- `Layers: Array<PrismBarLayer>`: Drawn in list order, the first at the bottom.
- `Thickness: PrismScalar`: Size across the bar.
- `FillPadding: Margin`: Space between the track's edge and the layers, on each side.
- `FillPaddingTokens: PrismSideTokens`: A theme number token for each side of Fill Padding. It comes before the number; a side with None keeps its number.
- `SegmentGap: float = 4 [0..]`: Space between the pieces of a segmented bar.
- `LayerGap: float = 2 [0..]`: Space between a layer with Own Shape and its neighbours. Not taken at the ends of the bar or of a segment.
- `IconSpacing: float = 4 [0..]`: Space between the bar and the icons above or below it.
- `TickInterval: float [0..]`: A tick every this many units of the bar's Max (every 25 health). 0: no ticks. None at the bar's two ends.
- `TickLook: PrismBarMarkerLook`
- `Markers: Array<PrismBarMarker>`: Markers the game places by name. Drawn above the layers and ticks, in list order.
