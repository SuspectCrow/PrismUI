# PrismCarousel

Parent: PanelWidget (engine)

Pages in one place, one in front at a time: news on a main menu, a character or a map to choose, "how to play". Every child is a page. More pages can come from data: give it an Entry Class and call Set Items. It is as large as its largest page, so the screen around it stays where it is when a page is turned. Left and right go through what is on the page first and turn it when nothing is left that way. At the first and the last page the focus leaves the carousel. The mouse has arrows, dots and the pages that peek from the sides. For buttons of your own, turn Show Arrows off and call Next Page and Previous Page.

## Settings

- `ActivePage: int32 [0..]`: The page in front, counted from 0. In the designer, selecting something on a page shows that page. A view model can bind to it both ways.
- `Peek: float [0..]`: How much of the pages beside the active one shows, in Slate units. 0: the active page takes the whole width. At most a third of it.
- `bWrap: bool`: The first page follows the last. The focus then stays inside with left and right, and leaves with up and down only.
- `bShowArrows: bool = true`: The arrow buttons for the mouse. They never take the focus.
- `bShowDots: bool = true`: The dots under the pages, one for each. They can be clicked.
- `AutoAdvance: float [0..]`: Seconds each page stays before the next one comes; after the last comes the first. 0: off. It waits while the pointer is over it, the focus is inside or the screen is not in front, and stops when the player turns a page, until the screen opens again.
- `EntryClass: Class<UserWidget>`: The widget Set Items makes for each item. It must implement User Object List Entry.
- `Style: PrismCarouselStyle`: A shared design. When set, it is used instead of the Look below.
- `StyleName: Name {if Style == nullptr}`: A style the theme has by this name (its Styles list), so another theme can give the carousel another design. None, or a name the theme does not have: the theme's Carousel.Default while the Look below is unchanged, or else the Look. Not used while a Style is set.
- `Look: PrismCarouselLook {if Style == nullptr}`: This carousel's own design. Used when no Style asset is set.
- `ThemeOverride: PrismTheme`: A theme for the carousel and everything on its pages. Empty follows the surrounding theme.

## Events

- `OnPageChanged(ActivePage: int32, Page: Widget)`: Another page came to the front, whoever asked for it.

## Functions

- `GetActivePage() -> int32`: The page in front, counted from 0, or -1 while there is none.
- `GetActivePageWidget() -> Widget`: The widget of the page in front, or nothing.
- `IsAutoAdvancing() -> bool`: Whether pages turn by themselves. False once the player has turned one, until the screen opens again.
- `NextPage()`: Turns to the next page for the player: Auto Advance stops, as with the arrows. Nothing happens at the last page without Wrap.
- `PreviousPage()`: Turns to the page before for the player: Auto Advance stops, as with the arrows. Nothing happens at the first page without Wrap.
- `SetActivePage(InPage: int32)`: Shows a page, counted from 0. Before the carousel has been on screen it is there at once. Auto Advance goes on from it.
- `SetAutoAdvance(Seconds: float)`: Seconds each page stays before the next one comes, 0 for never. It starts again even if the player had stopped it.
- `SetEntryClass(InClass: Class<UserWidget>)`: The widget made for each item, from the next Set Items on.
- `SetItems(InItems: Array<Object>)`: Makes a page of the Entry Class for each item, after the pages placed by hand. Pages of earlier items go. Each page gets its item in the event On List Item Object Set, as a row of a Prism List View does.
- `SetPeek(InPeek: float)`: How much of the pages beside the active one shows, in Slate units. 0: the active page takes the whole width.
- `GetItems() -> Array<Object>`, `GetNumPages() -> int32`, `SetLook(InLook: PrismCarouselLook)`, `SetShowArrows(bInShow: bool)`, `SetShowDots(bInShow: bool)`, `SetStyle(InStyle: PrismCarouselStyle)`, `SetStyleName(InName: Name)`, `SetThemeOverride(InTheme: PrismTheme)`, `SetWrap(bInWrap: bool)`
