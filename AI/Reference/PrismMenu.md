# PrismMenu

Parent: UserWidget (engine)

An open menu on the viewport: what a right click on an item, a player or a map marker offers. Add a Prism Menu component to the widget, or open one with the Show Prism Menu node. It has one highlight, which the pointer, the arrows, Tab and the gamepad all move. Enter or the gamepad's accept button chooses; right goes into a submenu, left or Back out of it; Back, or focus going anywhere else, closes the menu. The keyboard focus stays on the first menu while submenus are open, and goes back to where it was when the menu closes. It is made when it opens and dropped when it closes, and does no work while nothing moves. A submenu is another one of these. A menu with more rows than fit on the screen is cut off at the bottom: group them in submenus.

## Events

- `OnItemChosen(ItemId: Name, Item: PrismMenuItem)`: A row was chosen, in the menu or in a submenu. The menu has closed by then and given the focus back, so what this opens may take it; after a check row it is still open, and shows the items anew after this.
- `OnClosed()`: The menu has closed, whether or not something was chosen. Comes last.

## Functions

- `Close()`: Closes the menu and its submenus with nothing chosen.
- `RefreshItems()`: Shows the items as they are now, after the game changed a text, a check or whether one can be chosen.
- `IsOpen() -> bool`
