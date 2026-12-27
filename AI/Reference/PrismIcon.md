# PrismIcon

Parent: Widget (engine)

An icon of the theme, by its name in the theme's Icons list: change the theme and the icon follows. It takes the colour of the content it sits in, as Prism Text's Inherit does, so in a Prism Button it has the label's colour in every state. A name the theme does not have shows a grey checkerboard and writes a warning.

## Settings

- `Icon: Name`: An icon of the theme (its Icons list). None shows nothing in the game, a checkerboard in the designer. The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
- `Size: PrismScalar`: The icon's height, in pixels at 100% scale. The width follows a texture's aspect; a material is square.
- `bUseContentColor: bool = true`: On: the icon takes the colour of the content it sits in, such as a button's text colour in each state.
- `Color: PrismColor {if !bUseContentColor}`: Multiplied with the icon's own colours. White keeps them.

## Functions

- `SetColor(InColor: PrismColor)`: Gives the icon a colour of its own, multiplied with the icon's colours, instead of the content's.
- `SetIcon(InIcon: Name)`: Shows an icon of the theme. None shows nothing and takes no room.
- `SetSize(InSize: PrismScalar)`: The icon's height, in pixels at 100% scale: a number token (Icon.Md) or a value.
- `SetUseContentColor(bInUseContentColor: bool)`: On: the icon takes the colour of the content it sits in. Off: Color.
- `GetIcon() -> Name`
