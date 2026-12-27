# PrismToastLook

The design of a Prism Toast: its panel, its texts, its icon and time bar, what each kind looks like and how it comes and goes. In a Blueprint made from Prism Toast it styles the parts it knows by name (see Prism Toast).

## Settings

- `Panel: PrismShapeAppearance`: The toast's panel: fills, corners, border and shadow.
- `PanelPadding: Margin`: Space between the panel's edge and its content.
- `PanelPaddingTokens: PrismSideTokens`: A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number.
- `PanelWidth: float = 360 [0..]`: Every toast is this wide, so they line up; the texts wrap inside. 0 is as wide as its content.
- `StripWidth: float = 4 [0..]`: Width of the strip in the kind's colour, along the left. 0 hides it.
- `TitleTypography: Name = Label.Large`: Text style of the title.
- `BodyTypography: Name = Body.Small`: Text style of the body.
- `TitleSpacing: float = 2 [0..]`: Space between the title and the body.
- `ColumnSpacing: float = 12 [0..]`: Space between the strip, the icon and the texts.
- `IconSize: PrismScalar`: The icon's height.
- `TimeBarThickness: float = 2 [0..]`: Thickness of the bar that runs out with the notification's time. 0 hides it.
- `TimeBarTrack: PrismColor`: The time bar's empty part.
- `TimeBarSpacing: float = 10 [0..]`: Space between the texts and the time bar.
- `Info: PrismToastKindLook`
- `Success: PrismToastKindLook`
- `Warning: PrismToastKindLook`
- `Error: PrismToastKindLook`
- `Transition: PrismTransition`: How it comes and goes: it fades while the others move to make room. 0 seconds shows and hides it at once.
- `SlideDistance: float = 24 [0..]`: How far it slides in from the edge of the screen it is nearest to. 0 only fades.
