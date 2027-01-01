# PrismMenuItem

Parent: Object (engine)

One line of a Prism Menu. The menu shows it; what choosing it does is up to the game, which knows it by its Id.

## Settings

- `Kind: EPrismMenuItemKind(Item|Check|Heading|Separator) = Item`
- `Id: Name {if Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check}`: What the menu reports when this row is chosen.
- `Text: Text {if Kind != EPrismMenuItemKind::Separator}`
- `Icon: Name {if Kind == EPrismMenuItemKind::Item}`: An icon of the theme, in the row's text colour.
- `bChecked: bool {if Kind == EPrismMenuItemKind::Check}`: Whether a check row is on. The menu turns it over when the row is chosen, before it tells the game.
- `bDanger: bool {if Kind == EPrismMenuItemKind::Item}`: A row that destroys or loses something: it has the style's Danger Color.
- `bEnabled: bool = true {if Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check}`: Off: the row is greyed and cannot be chosen. To leave it out altogether, do not give it to the menu.
- `DisabledReason: Text {if !bEnabled && (Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check)}`: Why the row cannot be chosen, in a tooltip while it is highlighted. Empty shows none.
- `InputAction: InputAction`: Shows this action's key on the row, for the device in use. Pressing it while the menu is open chooses the row.
- `Key: Key`: Shows this key on the row, when no Input Action is set. Pressing it while the menu is open chooses the row.
- `Children: Array<PrismMenuItem> {if Kind == EPrismMenuItemKind::Item}`: The rows of the submenu this row opens. Empty: the row is something to choose.

## Functions

- `MakePrismMenuCheck(Id: Name, Text: Text, bChecked: bool) -> PrismMenuItem node "Make Prism Menu Check"`: Makes a row that is turned on and off.
- `MakePrismMenuItem(Id: Name, Text: Text, Icon: Name, bDanger: bool, bEnabled: bool, DisabledReason: Text) -> PrismMenuItem node "Make Prism Menu Item"`: Makes a row to choose. Set its other properties on the result.
- `MakePrismSubmenu(Text: Text, Icon: Name, Children: Array<PrismMenuItem>) -> PrismMenuItem node "Make Prism Submenu"`: Makes a row that opens a submenu.
- `MakePrismMenuHeading(Text: Text) -> PrismMenuItem node "Make Prism Menu Heading"`, `MakePrismMenuSeparator() -> PrismMenuItem node "Make Prism Menu Separator"`
