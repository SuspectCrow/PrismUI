# PrismLoadingFill

Parent: Widget (engine)

The fill of a Prism Button whose Busy Mode is Fill: it grows from the left with Set Loading Progress. A button that is clicked by holding it (Requires Hold) shows the hold with it too. Prism Button makes its own. In a Blueprint button, name one "LoadingFill" and put it inside the Background, over the whole of it (an Overlay with Fill alignment): it takes the background's corners and its content colour.

## Settings

- `Progress: float [0..1]`
- `Opacity: float = 0.25 [0..1]`: Share of the content colour's strength the fill is drawn with.

## Functions

- `SetProgress(InProgress: float)`: How much is done, 0..1.
- `GetProgress() -> float`
