# PrismTooltipWidget

Parent: UserWidget (engine)

The widget a tooltip shows. As it is, it is a small panel with an icon, a title, a body and a hint line. A Prism Tooltip Style asset changes its colours, texts and sizes and gives it an arrow. For a different layout make a Blueprint from it: name Prism Text widgets "TitleText", "BodyText" and "HintText" and an Image "IconImage" to have them filled in (each is optional), or implement On Content Changed and lay out anything you like. One Blueprint then serves as the tooltip template for every Prism Tooltip Area that names it.

## Settings

- `Content: PrismTooltipContent`

## Widgets a Blueprint of it can have, by name

- `TooltipPanel: PrismShape`: The ground of the tooltip. The arrow stands on its edge, so a design without one has no arrow.
- `TitleText: PrismText`
- `BodyText: PrismText`
- `HintText: PrismText`
- `IconImage: Image`

## Functions

- `OnContentChanged(NewContent: PrismTooltipContent)`: Called after the content was set, for tooltips with a layout of their own.
- `GetContent() -> PrismTooltipContent`, `SetContent(InContent: PrismTooltipContent)`
