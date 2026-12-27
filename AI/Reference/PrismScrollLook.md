# PrismScrollLook

The design of a scroll bar: a track, a thumb with looks per state, and how thick they are.

## Settings

- `Track: PrismShapeAppearance`: The groove the thumb moves in.
- `Thumb: PrismInteractiveLook`: The thumb. Hovered (the pointer is over the bar), Pressed (while dragged) and Disabled are the states it shows.
- `Thickness: PrismScalar`: Thickness of the track and the thumb.
- `HoverThickness: PrismScalar`: Thickness while the pointer is over the bar or the thumb is dragged. 0 keeps Thickness. The bar always takes the larger of the two, so growing never moves the content.
- `Padding: Margin`: Space between the bar's edges and its track.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `AutoHideDelay: float = 1 [0..]`: Auto Hide: seconds after the last scroll, or after the pointer leaves the bar, before it fades out.
- `Transition: PrismTransition`: How the bar grows under the pointer and fades in and out.
- `EdgeEffect: EPrismScrollEdgeEffect(Shadow|Fade) = Shadow`: What shows that there is more beyond an edge. Fade suits a ground that is not one colour. It costs more to draw than a shadow: two small copies of the screen per edge that fades.
- `EdgeShadow: PrismShapeAppearance {if EdgeEffect == EPrismScrollEdgeEffect::Shadow}`: A strip over the content at an edge that has more beyond it. Design it for the top edge: a gradient at 180 (pointing down, into the content) that fades out. The other edges turn it, gradients and corner radii, to face their way.
- `EdgeShadowSize: PrismScalar`: How far the shadow or the fade reaches into the content. It also comes in over this distance as the edge scrolls away.
