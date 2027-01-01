# PrismSelect

Parent: UserWidget (engine)

A dropdown to choose one item, or several, from a list. Items are objects, so an item can carry anything; Add Option makes simple labelled ones. Each row is a widget of Entry Class, so a row can look like anything too: an image, two lines of text, a badge. The list creates rows only for what is visible, so long lists are fine. A search field can filter the list by the items' text. The select owns the items and the selection; the dropdown is only a view of them and exists while it is open. That is why items and selection can be set at any time, also before the widget is on screen. Its design (header, dropdown panel, built-in rows) comes from a Style asset or its own Look, like other Prism widgets; a Theme Override applies to the select, its dropdown and its rows.

## Settings

- `Placeholder: Text`: Shown while nothing is selected.
- `DefaultOptions: Array<Text>`: Options to start with, as labels. More can be added at run time.
- `DefaultOptionTooltips: Array<Text>`: Tooltips of the Default Options, matched by position: the text beside an option's row while it is highlighted.
- `DefaultSelectedIndex: int32 = -1 [-1..]`: The default option selected at the start. -1 selects none.
- `SelectedIndex: int32 = -1`: Index of the selected item, or -1; with several selected, of the first one. A view model can bind to it both ways.
- `EntryClass: Class<UserWidget>`: The widget used for each row. Empty uses the built-in Prism Select Entry. It must implement User Object List Entry.
- `bMultiSelect: bool`: Several items can be selected; the dropdown stays open while choosing.
- `bAllowClear: bool {if !bMultiSelect}`: Clicking the selected item deselects it. Without it, a single selection can only be changed.
- `bSearchable: bool`: Shows a search field at the top of the dropdown.
- `SearchHint: Text {if bSearchable}`
- `EntryHeight: float = 36 [16..]`: Height of one row. The dropdown is sized from it, because a list cannot measure rows it has not created.
- `MaxListHeight: float = 288 [32..]`: The list grows with its items up to this height and scrolls beyond it.
- `Style: PrismSelectStyle`: A shared design. When set, it is used instead of the Look below.
- `StyleName: Name {if Style == nullptr}`: A style the theme has by this name (its Styles list), so another theme can give the select another design. None, or a name the theme does not have: the theme's Select.Default while the Look below is unchanged, or else the Look. Not used while a Style is set.
- `Look: PrismSelectLook {if Style == nullptr}`: This select's own design. Used when no Style asset is set. Rows from an Entry Class keep their own design.
- `ThemeOverride: PrismTheme`: A theme for the select, its dropdown and its rows. Empty follows the surrounding theme.

## Widgets a Blueprint of it can have, by name

- `Anchor: MenuAnchor`: The dropdown's anchor. In a Blueprint, a Menu Anchor named "Anchor" (a new Blueprint starts with one).
- `Header: PrismSelectHeader`: The button that opens the dropdown. In a Blueprint, a Prism Select Header named "Header".

## Events

- `OnSelectionChanged(Item: Object, bIsSelected: bool)`: An item was selected or deselected, by the user or from code.
- `OnOpenChanged(bIsOpen: bool)`

## Functions

- `AddOption(Label: Text, Value: Name) -> PrismSelectOption`: Adds a simple labelled item and returns it.
- `ChooseItem(Item: Object)`: What a click on a row does: with Multi Select it toggles the item; otherwise it selects it (or, with Allow Clear, deselects the selected one) and closes the dropdown.
- `FindOption(Value: Name) -> PrismSelectOption`: The option whose Value matches, among items made with Add Option.
- `FindSelectForEntry(Entry: UserWidget) -> PrismSelect`: The select a row belongs to. For rows made in Blueprint (see Entry Class).
- `GetDisplayText() -> Text`: What the header shows: the placeholder, the selected item's text, or the selected items' texts joined.
- `GetFilteredItems() -> Array<Object>`: The items the dropdown shows with the current search text.
- `GetItemText(Item: Object) -> Text`: The text an item is shown and searched by. A Prism Select Option gives its label; other objects give their name. Override it in a Blueprint of this class for items of your own.
- `GetItemTooltip(Item: Object) -> PrismTooltipContent`: What an item's tooltip says while its row is highlighted; empty shows none. A Prism Select Option gives its Tooltip. Override it in a Blueprint of this class for items of your own. Rows from an Entry Class show their own.
- `GetSelectedIndex() -> int32`: Index of the selected item among the items, or -1.
- `GetSelectedItem() -> Object`: The selected item; with several selected, the one selected first.
- `SetItems(InItems: Array<Object>)`: Replaces all items. Selected items that are not in the new list are deselected.
- `SetItemSelected(Item: Object, bSelected: bool)`: Selects or deselects one item. Without Multi Select, selecting an item deselects the others.
- `SetSearchText(InSearchText: Text)`: Filters the dropdown to the items whose text contains this, ignoring case. Empty shows all.
- `SetSelectedItem(Item: Object)`: Makes this the only selected item. Null clears the selection.
- `SetStyleName(InName: Name)`: Uses a style the theme has by this name. None returns to the Look.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for the select, its dropdown and its rows. Null follows the surrounding theme again.
- `AddItem(Item: Object)`, `ClearItems()`, `ClearSelection()`, `Close()`, `GetItemAt(Index: int32) -> Object`, `GetItemCount() -> int32`, `GetSelectedItems() -> Array<Object>`, `IsItemSelected(Item: Object) -> bool`, `IsMultiSelect() -> bool`, `IsOpen() -> bool`, `Open()`, `RemoveItem(Item: Object)`, `SetLook(InLook: PrismSelectLook)`, `SetSelectedIndex(Index: int32)`, `SetStyle(InStyle: PrismSelectStyle)`
