# PrismMenuComponent

Parent: UIComponent (engine)

Gives the widget it is added to a context menu: Add Component > Prism Menu in the Widget Blueprint's Details panel. It opens at the pointer by a right click on the widget, and over the widget by the Menu Action of Project Settings > Prism UI (the gamepad's top face button), the keyboard's Menu key or Shift+F10 while the focus is in it. Of two such widgets inside each other the inner one's opens. Its rows are the Items set here, or those the game gives in On Menu Opening: what an item can do right now. On a list it is the menu of its items: see Get List Item. In the graph it is a variable named after itself and its widget. It is added in the designer only: the engine has no way to add one in the game. Its widget has to notice the pointer: a Prism Text or a Prism Icon needs the Visibility Visible.

## Settings

- `Items: Array<PrismMenuItem>`: The rows. Empty when the game gives them in On Menu Opening.
- `Style: PrismMenuStyle`: The menu's design.
- `StyleName: Name {if Style == nullptr}`: A design the theme has by this name (its Styles list). None, or a name the theme does not have: the theme's Menu.Default, or else the built-in design.

## Events

- `OnMenuOpening(Component: PrismMenuComponent)`: The menu is about to open: the time to give it the rows that fit now. With none it does not open.
- `OnItemChosen(ItemId: Name, Item: PrismMenuItem)`: A row was chosen. The menu has closed by then, and the focus is back on the widget; after a check row it is open.
- `OnMenuClosed()`: The menu has closed, whether or not something was chosen.

## Functions

- `GetListItem() -> Object`: On a list view, tile view or tree view: the item the menu was opened for, which On Menu Opening looks at. That is the one under the pointer, which a right click also selects, or the selected one when a key opened the menu. None beside the items, and on any other widget.
- `GetMenu() -> PrismMenu`: The open menu, or none.
- `OpenMenu()`: Opens the menu over the widget, as its key does. Also for a button that says so, where nobody would look for a menu.
- `OpenMenuAtPointer()`: Opens the menu at the pointer, as a right click does.
- `SetItems(InItems: Array<PrismMenuItem>)`: Gives the menu its rows. Call it in On Menu Opening, or whenever they change; an open menu is not touched.
- `CloseMenu()`, `GetItems() -> Array<PrismMenuItem>`, `IsMenuOpen() -> bool`
