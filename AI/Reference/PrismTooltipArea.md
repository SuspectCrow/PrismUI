# PrismTooltipArea

Parent: ContentWidget (engine)

Gives the widget inside it a tooltip. The tooltip appears after a delay when the pointer rests on the content or when keyboard or gamepad focus moves into it, and goes away when that ends. It is placed beside the content (or follows the pointer), moves to the other side when there is no room, and is kept inside the screen. The tooltip is shown on top of the screen and never takes input or focus: it cannot get in the way of clicks or of CommonUI's input routing. In a Widget Blueprint the Prism Tooltip component (Add Component) does the same without a widget around the content.

## Settings

- `Content: PrismTooltipContent`
- `TooltipClass: Class<PrismTooltipWidget>`: A tooltip with a layout of its own. Empty uses the built-in Prism Tooltip.
- `Style: PrismTooltipStyle`: The tooltip's design: colours, texts, sizes, an arrow.
- `StyleName: Name {if Style == nullptr}`: A design the theme has by this name (its Styles list). None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design. A Tooltip Class keeps its own design.
- `Placement: EPrismTooltipPlacement(Top|Bottom|Left|Right|Cursor) = Top`: The side of the content the tooltip appears on, or Cursor to follow the pointer.
- `Alignment: EPrismTooltipAlignment(Start|Center|End) = Center {if Placement != EPrismTooltipPlacement::Cursor}`: Whether the tooltip starts where the content starts, is centred on it, or ends where it ends.
- `Offset: float = 8 [0..]`: Space between the content (or the pointer) and the tooltip.
- `ShowDelay: float = 0.3 [0..]`: Seconds the pointer or the focus has to stay before the tooltip appears.
- `Duration: float [0..]`: Seconds the tooltip stays. 0 keeps it for as long as the pointer or the focus is there.
- `FadeInTime: float = 0.1 [0..]`: Seconds the tooltip takes to fade in. 0 shows it at once.
- `bShowOnFocus: bool = true`: Also show the tooltip when keyboard or gamepad focus moves into the content.
- `ZOrder: int32 = 10000`: Drawn above everything else the screen adds to the viewport.

## Functions

- `GetTooltipWidget() -> PrismTooltipWidget`: The tooltip widget, once it has been shown for the first time.
- `ShowTooltip()`: Shows the tooltip now, without waiting for the delay.
- `HideTooltip()`, `IsTooltipVisible() -> bool`, `SetTooltipContent(InContent: PrismTooltipContent)`
