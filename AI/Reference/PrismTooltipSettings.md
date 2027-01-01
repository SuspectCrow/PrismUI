# PrismTooltipSettings

What a tooltip says and how it behaves.

## Settings

- `Content: PrismTooltipContent`
- `TooltipClass: Class<PrismTooltipWidget>`: A tooltip with a layout of its own. Empty uses the built-in Prism Tooltip.
- `Style: PrismTooltipStyle`: The tooltip's design: colours, texts, sizes, an arrow.
- `StyleName: Name {if Style == nullptr}`: A design the theme has by this name (its Styles list). None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design. A Tooltip Class keeps its own design.
- `Placement: EPrismTooltipPlacement(Top|Bottom|Left|Right|Cursor) = Top`: The side of the widget the tooltip appears on, or Cursor to follow the pointer.
- `Alignment: EPrismTooltipAlignment(Start|Center|End) = Center {if Placement != EPrismTooltipPlacement::Cursor}`: Whether the tooltip starts where the widget starts, is centred on it, or ends where it ends.
- `Offset: float = 8 [0..]`: Space between the widget (or the pointer) and the tooltip.
- `ShowDelay: float = 0.3 [0..]`: Seconds the pointer or the focus has to stay before the tooltip appears.
- `Duration: float [0..]`: Seconds the tooltip stays. 0 keeps it for as long as the pointer or the focus is there.
- `FadeInTime: float = 0.1 [0..]`: Seconds the tooltip takes to fade in. 0 shows it at once.
- `bShowOnFocus: bool = true`: Also show the tooltip when keyboard or gamepad focus moves into the widget.
- `ZOrder: int32 = 10000`: Drawn above everything else the screen adds to the viewport.
