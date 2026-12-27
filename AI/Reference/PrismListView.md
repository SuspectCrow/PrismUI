# PrismListView

Parent: CommonListView (engine)

CommonUI's List View with a Prism scroll bar. Items, entry widgets, selection, scrolling, navigation and focus are CommonUI's List View, unchanged: rows are made only for what is visible and reused while scrolling. An entry that is a Prism Button (any CommonUI button) shows the list's selection as its Selected state. What Prism adds is the bar and its frame, as on the Prism Scroll Box: a themed track and thumb, beside the rows or over their edge, edge strips, and scrolling with the right stick.

## Settings

- `Style: PrismScrollStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismScrollLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `BarVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide) = WhenNeeded`: When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll.
- `BarPlacement: EPrismScrollBarPlacement(Beside|Overlay) = Beside`: Beside the rows (the rows get narrower) or over their edge (the rows keep their size).
- `BarGap: float = 4 [0..]`: Beside: space between the rows and the bar. Overlay: space between the bar and the rows' edge.
- `bShowEdgeShadows: bool = true`: Strips over the rows at the edges that have more beyond them. Their look is the style's Edge Shadow.
- `bRightStickScroll: bool = true`: The gamepad's right stick scrolls the rows (up and down, or left and right for a horizontal list) while focus is in the list. It moves the view, not the selection.
- `RightStickSpeed: float = 1200 [0..] {if bRightStickScroll}`: Slate units per second with the stick tilted all the way. The same at any frame rate.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetBarPlacement(InPlacement: EPrismScrollBarPlacement(Beside|Overlay))`, `SetBarVisibility(InVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide))`, `SetLook(InLook: PrismScrollLook)`, `SetShowEdgeShadows(bInShow: bool)`, `SetStyle(InStyle: PrismScrollStyle)`
