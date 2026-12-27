# PrismText

Parent: TextBlock (engine)

Text that takes its font, size, line height, letter spacing and colour from a text style of the theme (Heading.Large, Body.Medium...). Change the theme's font and every Prism Text follows. Its colour can be a gradient over the whole text (Color Mode Gradient). Effects add shadows (several: drop, inner or long, each with its blur and colour) and a material the letters are drawn with (an image, or a material of your own). A Text Style asset holds all of it for many texts at once. It is the engine's Text widget underneath, so localisation, shaping, right-to-left text, font fallback, wrapping and clipping behave exactly as they do there. Clear the Typography token and it is a plain Text widget again.

## Settings

- `Style: PrismTextStyle`: A shared design: text style, colour and effects. When set, it is used instead of the settings below.
- `Typography: Name = Body.Medium {if Style == nullptr}`: Text style of the theme. None leaves the font settings of the widget as they are.
- `ColorMode: EPrismTextColorMode(Theme|Custom|Inherit|Gradient) = Theme {if Style == nullptr}`
- `TextColor: PrismColor {if Style == nullptr && ColorMode == EPrismTextColorMode::Custom}`
- `TextGradient: PrismGradient {if Style == nullptr && ColorMode == EPrismTextColorMode::Gradient}`: The gradient the letters are drawn with, over the whole text box: across every line, and by where a letter is, not its place in the line. Its stops can be theme tokens. It replaces the Material of the effects; with no stops the text takes its theme colour.
- `Effects: PrismTextEffects {if Style == nullptr}`: Shadows under the text and the material its letters are drawn with. Used when no Style is set.
- `TextVerticalAlignment: EVerticalAlignment(VAlign_Fill|VAlign_Top|VAlign_Center|VAlign_Bottom) = VAlign_Fill`: Where the text sits when its slot gives it more height than it needs (a Fill slot, a fixed-height row). Fill is the engine's behaviour (text at the top) and costs nothing; any other value wraps the text in a box.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `SetEffects(InEffects: PrismTextEffects)`: Sets this text's own shadows and material (used when no Style is set). Shadows show on a text whose shadow list had at least one entry when it was built; give it a hidden one to add shadows at run time.
- `SetStyle(InStyle: PrismTextStyle)`: Uses a shared design (text style, colour, effects) instead of this text's own. Null goes back to its own.
- `SetTextColor(InColor: PrismColor)`: Sets a colour of its own for this text (and switches the colour mode to Custom).
- `SetTextColorToken(Token: Name, Opacity: float)`: Sets a colour of the theme by its name (Text.Secondary, Danger...). The text follows the theme when it changes.
- `SetTextColorValue(Color: LinearColor)`: Sets a fixed colour, the same in every theme.
- `SetTextGradient(InGradient: PrismGradient)`: Sets a gradient of its own for this text (and switches the colour mode to Gradient).
- `SetTextVerticalAlignment(InAlignment: EVerticalAlignment(VAlign_Fill|VAlign_Top|VAlign_Center|VAlign_Bottom))`: Where the text sits when its slot gives it more height than it needs. Changing it on a widget that is already on screen works when it was built with an alignment other than Fill; otherwise it applies the next time the widget is built.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetTypography(InTypography: Name)`: Switches the text style (a Typography token of the theme). A Text Style asset, when set, takes precedence.
- `GetEffects() -> PrismTextEffects`, `GetStyle() -> PrismTextStyle`, `GetTextGradient() -> PrismGradient`, `GetTypography() -> Name`, `SetColorMode(InColorMode: EPrismTextColorMode(Theme|Custom|Inherit|Gradient))`
