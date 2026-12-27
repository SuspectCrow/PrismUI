# PrismTooltipComponent

Parent: UIComponent (engine)

Gives the widget it is added to a tooltip: Add Component > Prism Tooltip in the Widget Blueprint's Details panel. It behaves as Prism Tooltip Area does, without a widget of its own in the hierarchy. In the graph it is a variable named after itself and its widget. It is added in the designer only: the engine has no way to add one in the game. Its widget has to notice the pointer: a Prism Text or a Prism Icon needs the Visibility Visible. It listens to its widget's Slate widget and puts nothing around it, though the engine lets a component do that: in 5.8 only a Canvas Panel can remove a widget that has something around it, every other panel leaves it on the screen.

## Settings

- `Settings: PrismTooltipSettings`

## Functions

- `GetTooltipWidget() -> PrismTooltipWidget`: The tooltip widget, once it has been shown for the first time.
- `ShowTooltip()`: Shows the tooltip now, without waiting for the delay.
- `HideTooltip()`, `IsTooltipVisible() -> bool`, `SetTooltipContent(InContent: PrismTooltipContent)`
