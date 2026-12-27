# PrismDialogLook

The design of a Prism Dialog: the darkened screen behind it, its panel, its texts, its buttons' spacing and how it comes and goes. In a Blueprint made from Prism Dialog it styles the parts it knows by name (see Prism Dialog).

## Settings

- `Backdrop: PrismShapeAppearance`: What covers the screen behind the dialog. Background Blur blurs the game under it.
- `Panel: PrismShapeAppearance`: The dialog's panel: fills, corners, border and shadow.
- `PanelPadding: Margin`: Space between the panel's edge and its content.
- `PanelPaddingTokens: PrismSideTokens`: A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number.
- `PanelMaxWidth: float = 480 [0..]`: The panel is never wider than this; the body wraps inside it.
- `TitleTypography: Name = Heading.Small`: Text style of the title.
- `BodyTypography: Name = Body.Medium`: Text style of the body.
- `TitleSpacing: float = 8 [0..]`: Space between the title and the body.
- `ButtonsSpacing: float = 24 [0..]`: Space between the text and the buttons.
- `ButtonSpacing: float = 8 [0..]`: Space between two buttons.
- `ButtonAlignment: EHorizontalAlignment(HAlign_Fill|HAlign_Left|HAlign_Center|HAlign_Right) = HAlign_Right`: Where the row of buttons sits in the panel.
- `Transition: PrismTransition`: How the dialog fades in when it opens and out when it closes. 0 seconds shows and hides it at once.
- `OpenScale: float = 0.96 [0.5..1.5]`: The panel's size as it starts to open (and as it ends closing), growing to full size with the fade. 1 is no change.
- `OpenSound: Name = Sound.Open`: The dialog opens. None is silent.
- `CloseSound: Name = Sound.Close`: The dialog closes: answered, cancelled or out of time. The button clicked for it adds nothing.
