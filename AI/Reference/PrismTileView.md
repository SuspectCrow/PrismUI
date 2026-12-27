# PrismTileView

Parent: CommonTileView (engine)

CommonUI's Tile View with a Prism scroll bar: a grid of entries, such as an inventory or a character roster. Items, entry widgets, selection, scrolling, navigation and focus are CommonUI's Tile View, unchanged: tiles are made only for what is visible and reused while scrolling. An entry that is a Prism Button (any CommonUI button) shows the view's selection as its Selected state. What Prism adds is the bar and its frame, as on the Prism Scroll Box: a themed track and thumb, beside the tiles or over their edge, edge strips, and scrolling with the right stick.

## Settings

- `Style: PrismScrollStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismScrollLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `BarVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide) = WhenNeeded`: When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll.
- `BarPlacement: EPrismScrollBarPlacement(Beside|Overlay) = Beside`: Beside the tiles (the view for them gets narrower) or over their edge (it keeps its size).
- `BarGap: float = 4 [0..]`: Beside: space between the tiles and the bar. Overlay: space between the bar and the tiles' edge.
- `bShowEdgeShadows: bool = true`: Strips over the tiles at the edges that have more beyond them. Their look is the style's Edge Shadow.
- `bRightStickScroll: bool = true`: The gamepad's right stick scrolls the tiles (up and down, or left and right for a horizontal view) while focus is in the view. It moves the view, not the selection.
- `RightStickSpeed: float = 1200 [0..] {if bRightStickScroll}`: Slate units per second with the stick tilted all the way. The same at any frame rate.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetBarPlacement(InPlacement: EPrismScrollBarPlacement(Beside|Overlay))`, `SetBarVisibility(InVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide))`, `SetLook(InLook: PrismScrollLook)`, `SetShowEdgeShadows(bInShow: bool)`, `SetStyle(InStyle: PrismScrollStyle)`
