# PrismShowMenuAction

Parent: BlueprintAsyncActionBase (engine)

The Show Prism Menu node: opens a menu and goes on from On Chosen with the chosen row, or from On Cancelled.

## Events

- `OnChosen(ItemId: Name, Item: PrismMenuItem)`: A row was chosen. The menu has closed by then. Runs for every check row turned over too, and then it is still open.
- `OnCancelled(ItemId: Name, Item: PrismMenuItem)`: The menu closed and nothing was chosen in it.

## Functions

- `ShowPrismMenu(WorldContextObject: Object, Items: Array<PrismMenuItem>, ForWidget: Widget, Style: PrismMenuStyle, StyleName: Name, OwningPlayer: PlayerController) -> PrismShowMenuAction node "Show Prism Menu"`: Opens a Prism Menu. A widget whose menu opens by a right click or a key has the Prism Menu component instead. @param Items Its lines, in order, from the Make Prism Menu nodes. @param ForWidget What the menu is for: it opens over this widget, in its theme. Empty opens it at the pointer. @param Style The menu's design. Empty uses the style name. @param StyleName A style the theme has by this name. None uses the theme's Menu.Default, or the built-in design. @param OwningPlayer The player whose input it takes. Empty uses the widget's player, or the first local one.
