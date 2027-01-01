# PrismTileView

Parent: CommonTileView (engine)

CommonUI's Tile View with a Prism scroll bar: a grid of entries, such as an inventory or a character roster. Items, entry widgets, selection, scrolling, navigation and focus are CommonUI's Tile View, unchanged: tiles are made only for what is visible and reused while scrolling. An entry that is a Prism Button (any CommonUI button) shows the view's selection as its Selected state. What Prism adds is the bar and its frame, as on the Prism Scroll Box: a themed track and thumb, beside the tiles or over their edge, edge strips, and scrolling with the right stick. With Allow Drag Drop on, an item can be carried to another place, in this view or in another Prism Tile View that has it on: with the mouse, and with keys or a gamepad (the Move Action of the Prism UI settings picks it up, directions carry it, accept puts it down, back gives up). The game says where it may go and does what the drop means. An empty place is an item of the game too: an item object that stands for nothing.

## Settings

- `Style: PrismScrollStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismScrollLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `BarVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide) = WhenNeeded`: When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll.
- `BarPlacement: EPrismScrollBarPlacement(Beside|Overlay) = Beside`: Beside the tiles (the view for them gets narrower) or over their edge (it keeps its size).
- `BarGap: float = 4 [0..]`: Beside: space between the tiles and the bar. Overlay: space between the bar and the tiles' edge.
- `bShowEdgeShadows: bool = true`: Strips over the tiles at the edges that have more beyond them. Their look is the style's Edge Shadow.
- `bRightStickScroll: bool = true`: The gamepad's right stick scrolls the tiles (up and down, or left and right for a horizontal view) while focus is in the view. It moves the view, not the selection.
- `RightStickSpeed: float = 1200 [0..] {if bRightStickScroll}`: Slate units per second with the stick tilted all the way. The same at any frame rate.
- `DragStyle: PrismDragStyle {if bAllowDragDrop}`: The design of a carried item and of the places it is carried over.
- `DragStyleName: Name {if bAllowDragDrop && DragStyle == nullptr}`: A drag style the theme has by this name. None, or a name the theme does not have: the theme's Drag.Default, or else the built-in design.
- `DragScrollSpeed: float = 700 [0..] {if bAllowDragDrop}`: Slate units per second the view scrolls while an item is held at its edge with the mouse. 0 does not scroll.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Events

- `OnCanPickUp(Drag: PrismItemDrag)`: Asked before an item is picked up. Call Refuse on the drag for one that stays where it is, such as an empty place.
- `OnCanDrop(Drag: PrismItemDrag)`: Asked on the view an item is carried over, for each place it comes to and again when it is put down. Call Refuse on the drag when it cannot go there. Not asked for the place it was taken from.
- `OnItemDropped(Drag: PrismItemDrag)`: An item was put down on a place of this view. Nothing has moved yet: change the game's data here (move, swap or stack) and refresh the entries of both places.
- `OnDragStateChanged(bDragging: bool)`: An item of this view was picked up, or is no longer carried: put down or not. For the keys a screen shows meanwhile.

## Functions

- `CancelItemDrag()`: Puts the item that is carried out of this view back where it was.
- `GetItemDrag() -> PrismItemDrag`: The item that is carried out of this view now, or none.
- `PickUpItem(Item: Object) -> bool`: Picks an item of this view up as the Move Action does, to be carried with keys or a gamepad. For a Move row in a menu. Returns false when Allow Drag Drop is off or the game refuses it.
- `SetDragStyleName(InName: Name)`: Uses the drag style the theme has by this name. None returns to the theme's Drag.Default, or else the built-in design.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetBarPlacement(InPlacement: EPrismScrollBarPlacement(Beside|Overlay))`, `SetBarVisibility(InVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide))`, `SetDragStyle(InStyle: PrismDragStyle)`, `SetLook(InLook: PrismScrollLook)`, `SetShowEdgeShadows(bInShow: bool)`, `SetStyle(InStyle: PrismScrollStyle)`
