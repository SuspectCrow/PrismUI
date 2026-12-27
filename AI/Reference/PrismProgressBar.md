# PrismProgressBar

Parent: Widget (engine)

A progress bar with an independent track, fill and buffer. Horizontal or vertical, from either end, plain or segmented, with a value that animates and an indeterminate mode for work of unknown length. Thickness is a number of its own, not something derived from an image. As a Ring the same bar is bent into a circle: hold progress, cooldowns, downloads. A ring draws colours and gradients only.

## Settings

- `Style: PrismProgressBarStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismProgressBarLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `Percent: float = 0.5 [0..1]`: The value, 0 to 1. A view model can bind to it; setting it this way animates as Set Percent does.
- `BufferPercent: float [0..1]`
- `bIndeterminate: bool`
- `Shape: EPrismProgressShape(Bar|Ring) = Bar`
- `Direction: EPrismProgressDirection(LeftToRight|RightToLeft|BottomToTop|TopToBottom) = LeftToRight`
- `Segments: int32 = 1 [1..]`: Cuts the bar into this many equal pieces. 1 is a plain bar.
- `Length: float = 200 [0..] {if Shape == EPrismProgressShape::Bar}`: The length the bar asks for along its axis. A Fill slot stretches it.
- `Diameter: float = 64 [0..] {if Shape == EPrismProgressShape::Ring}`: The size the ring asks for. A Fill slot stretches it, as far as it stays round.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `SetBufferPercent(InPercent: float)`: Sets the buffer value, 0 to 1. It is drawn only where it is ahead of the value.
- `SetIsIndeterminate(bInIndeterminate: bool)`: Shows a piece moving back and forth instead of a value, for work whose length is not known.
- `SetPercent(InPercent: float, bAnimate: bool)`: Sets the value, 0 to 1. The fill moves there with the style's value transition unless bAnimate is false.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `GetPercent() -> float`, `SetDirection(InDirection: EPrismProgressDirection(LeftToRight|RightToLeft|BottomToTop|TopToBottom))`, `SetLook(InLook: PrismProgressBarLook)`, `SetSegments(InSegments: int32)`, `SetShape(InShape: EPrismProgressShape(Bar|Ring))`, `SetStyle(InStyle: PrismProgressBarStyle)`
