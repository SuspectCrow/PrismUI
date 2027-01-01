# PrismSelectLook

The design of a Prism Select: the header (the field that is always visible), the dropdown's panel and its rows. The header's arrow (without an Arrow Icon) and the rows' check marks are Prism Indicators with looks of their own.

## Settings

- `Header: PrismInteractiveLook`: The header and what hover, press, focus and disabled change about it.
- `HeaderPadding: Margin`: Space between the header's edge and its text.
- `HeaderPaddingTokens: PrismSideTokens`: A theme number token for each side of Header Padding. It comes before the number; a side with None keeps its number.
- `HeaderMinHeight: PrismScalar`: The header is at least this tall. Usually a Control.Height.* token.
- `HeaderTypography: Name = Body.Medium`: Text style of the header.
- `PlaceholderColor: PrismColor`: Colour of the placeholder, shown while nothing is selected.
- `ArrowIcon: Name`: An icon of the theme in place of the built-in arrow, drawn pointing down, in the header text's colour. None: the arrow.
- `ArrowIconSize: PrismScalar {if ArrowIcon != 'None'}`: Height of the Arrow Icon.
- `bTurnArrowIcon: bool = true {if ArrowIcon != 'None'}`: The Arrow Icon turns upside down while the dropdown is open, with the header's Transition.
- `Panel: PrismShapeAppearance`: The dropdown's panel: fills, corners, border and shadow.
- `PanelPadding: Margin`: Space between the panel's edge and its rows.
- `PanelPaddingTokens: PrismSideTokens`: A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number.
- `SearchSpacing: float = 4 [0..]`: Space between the search field and the list.
- `ScrollStyle: PrismScrollStyle`: The dropdown's scroll bar, beside the rows while they do not all fit. Empty uses a Prism Scroll Style's defaults.
- `Entry: PrismInteractiveLook`: A row and what the highlight (Hovered), being chosen (Selected) and disabled change about it.
- `EntryPadding: Margin`: Space inside a row.
- `EntryPaddingTokens: PrismSideTokens`: A theme number token for each side of Entry Padding. It comes before the number; a side with None keeps its number.
- `EntryTypography: Name = Body.Medium`: Text style of a row.
- `MarkSpacing: float = 8 [0..]`: Space between a row's text and its check mark, and between the header's text and its arrow.
- `TooltipClass: Class<PrismTooltipWidget>`: An option's tooltip with a layout of its own. Empty: the built-in Prism Tooltip.
- `TooltipStyle: PrismTooltipStyle`: The design of an option's tooltip: colours, texts, sizes, an arrow.
- `TooltipStyleName: Name {if TooltipStyle == nullptr}`: A tooltip design the theme has by this name. None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design.
- `TooltipAlignment: EPrismTooltipAlignment(Start|Center|End) = Center`: Whether the tooltip starts where the row starts, is centred on it, or ends where it ends.
- `TooltipPlacement: EPrismTooltipPlacement(Top|Bottom|Left|Right|Cursor) = Right`: The side of the dropdown an option's tooltip appears on, level with its row. It never covers the dropdown, which is drawn over it, so Cursor counts as Right.
- `TooltipOffset: float = 8 [0..]`: Space between the dropdown and the tooltip.
- `TooltipDelay: float = 0.3 [0..]`: Seconds the highlight has to stay on a row before its tooltip appears.
- `OpenSound: Name = Sound.Open`: The dropdown opens. None is silent, as for each of these.
- `CloseSound: Name = Sound.Close`: The dropdown closes with nothing chosen.
- `HighlightSound: Name = Sound.Hover`: The highlight moves to another row, by keys or the pointer.
- `ChooseSound: Name = Sound.Click`: A row is chosen.
