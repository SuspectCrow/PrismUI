# PrismDragLook

The design of an item that is carried out of a Prism Tile View, and of the places it is carried over.

## Settings

- `Carried: PrismShapeAppearance`: What lies under the carried item: its shadow, and a fill for an entry that has none.
- `CarriedScale: float = 1.08 [0.1..]`: Size of the carried item, as a share of its tile.
- `CarriedOpacity: float = 1 [0..1]`
- `CarriedOffset: Vector2D`: With keys or a gamepad, how far the carried item is held off the place it is over, as a share of the tile, so the place shows.
- `SourceOpacity: float = 0.4 [0..1]`: Opacity of the tile the item was taken from, until it is put down. 0 hides it, 1 leaves it as it is.
- `Allowed: PrismShapeAppearance`: Drawn over the place the item can be put in.
- `Refused: PrismShapeAppearance`: Drawn over a place the game refuses.
- `TooltipStyle: PrismTooltipStyle`: The design of the tooltip that says why a place is refused. Empty: the built-in Prism Tooltip.
- `TooltipStyleName: Name {if TooltipStyle == nullptr}`: A tooltip design the theme has by this name. None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design.
- `PickUpSound: Name = Sound.Toggle`: An item is picked up. None is silent, as for each of these.
- `DropSound: Name = Sound.Click`: It is put down. A sound the game plays in On Item Dropped is heard in its place.
- `RefuseSound: Name = Sound.Error`: The player tries to put it in a refused place.
- `CancelSound: Name = Sound.Back`: The player gives up, or puts it back where it was.
