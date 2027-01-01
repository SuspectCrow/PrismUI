# PrismCarouselLook

The design of a Prism Carousel: how its pages move, the two arrows and the position dots.

## Settings

- `Transition: PrismTransition`: How a page moves away and the next one comes. 0 seconds changes them at once, as reduced motion does.
- `PageSpacing: PrismScalar`: Space between two pages.
- `NeighborOpacity: float = 0.45 [0..1]`: Opacity of the pages beside the active one, which show when the carousel has a Peek.
- `NeighborScale: float = 0.94 [0.1..1]`: Size of the pages beside the active one, as a share of their full size.
- `Frame: PrismInteractiveLook`: Drawn over the pages, around them. Usually only a focus ring: a page with nothing to focus leaves the focus to the carousel.
- `Arrow: PrismInteractiveLook`: An arrow button. Disabled is the look of an arrow that has no page on its side.
- `ArrowSize: float = 44 [0..]`: Width and height of an arrow button.
- `ArrowHeadSize: PrismScalar`: Width and height of the arrow head inside its button.
- `ArrowInset: PrismScalar`: Space between an arrow and the carousel's edge.
- `DotSize: float = 8 [0..]`: Width and height of a dot.
- `ActiveDotWidth: float = 32 [0..]`: Width of the active page's dot. It fills up while the carousel turns its pages by itself.
- `DotSpacing: float = 10 [0..]`: Space between two dots. Dots and spaces shrink together when they do not all fit.
- `DotsGap: PrismScalar`: Space between the pages and the row of dots.
- `DotColor: PrismColor`
- `HoveredDotColor: PrismColor`: The dot under the pointer.
- `ActiveDotColor: PrismColor`
- `PageSound: Name = Sound.Tick`: The player turns to another page. None is silent.
