# PrismMenuLook

The design of a Prism Menu and of the submenus it opens: the panel, its rows, headings and separators.

## Settings

- `Panel: PrismShapeAppearance`: The menu's panel: fills, corners, border and shadow.
- `PanelPadding: Margin`: Space between the panel's edge and its rows.
- `PanelPaddingTokens: PrismSideTokens`: A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number.
- `MinWidth: float = 200 [0..]`: The menu is at least this wide. Longer texts make it wider.
- `Row: PrismInteractiveLook`: A row and what its states change: Hovered is the highlight, which the pointer, the keys and the gamepad all move; Selected a check row that is on; Disabled a row that cannot be chosen. Focused is the highlight on such a row, as a disabled look takes no hover.
- `DangerColor: PrismColor`: Colour of the text and icon of a dangerous row, such as Delete.
- `RowPadding: Margin`: Space inside a row.
- `RowPaddingTokens: PrismSideTokens`: A theme number token for each side of Row Padding. It comes before the number; a side with None keeps its number.
- `RowMinHeight: PrismScalar`: A row is at least this tall. Usually a Control.Height.* token.
- `RowTypography: Name = Body.Medium`: Text style of a row.
- `IconSize: PrismScalar`: Height of a row's icon, and the width kept for it in every row of a menu that has an icon or a check mark.
- `IconSpacing: float = 10 [0..]`: Space between a row's icon and its text.
- `KeySpacing: float = 24 [0..]`: The least space between a row's text and its key or submenu arrow.
- `KeyHintStyle: PrismKeyHintStyle`: The design of the keys shown on rows. Empty: the built-in Prism Key Hint.
- `HeadingTypography: Name = Label.Small`: Text style of a heading.
- `HeadingColor: PrismColor`
- `HeadingPadding: Margin`: Space around a heading's text.
- `HeadingPaddingTokens: PrismSideTokens`: A theme number token for each side of Heading Padding. It comes before the number; a side with None keeps its number.
- `SeparatorColor: PrismColor`
- `SeparatorThickness: PrismScalar`
- `SeparatorPadding: Margin`: Space around a separator's line.
- `SeparatorPaddingTokens: PrismSideTokens`: A theme number token for each side of Separator Padding. It comes before the number; a side with None keeps its number.
- `SubmenuDelay: float = 0.2 [0..]`: Seconds the pointer has to stay on a row before its submenu opens or the one beside it closes. Keys do not wait.
- `SubmenuOffset: float = -2`: Space between a menu and its submenu. Below 0 they overlap.
- `TooltipStyle: PrismTooltipStyle`: The design of the tooltip that says why a row cannot be chosen.
- `TooltipStyleName: Name {if TooltipStyle == nullptr}`: A tooltip design the theme has by this name. None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design.
- `Transition: PrismTransition`: How a menu fades in. It closes at once, so it is never in the way. 0 seconds shows it at once.
- `OpenSound: Name = Sound.Open`: A menu or a submenu opens. None is silent, as for each of these.
- `CloseSound: Name = Sound.Close`: The menu closes with nothing chosen.
- `HighlightSound: Name = Sound.Hover`: The highlight moves to another row, by keys or the pointer.
- `ChooseSound: Name = Sound.Click`: A row is chosen. What the choice opens is heard in its place.
- `ToggleSound: Name = Sound.Toggle`: A check row is turned on or off.
