# PrismRichText

Parent: CommonRichTextBlock (engine)

Rich text styled by the theme. Every text style of the theme is a tag of its own, with no Data Table to keep: <Heading.Small>Title</>, and any tag takes a colour token: <Body.Medium color="Error">-25</>. Shortcuts: <b>bold</>, <i>italic</> (the default style's Bold and Italic typefaces) and <c color="Primary">colour only</>. Untagged text takes the Typography token and colour, as a Prism Text does. Switch the theme and every tag follows. It is CommonUI's Rich Text underneath: <input action="..."/> icons, <text ...>, scrolling and the engine's decorators (images) work as there. A Text Style Set still adds its rows as tags; a theme text style of the same name wins. Tags do not nest (the engine's markup has no nesting), and a tag always closes with </>. <a id="help">Help</> is a link: the mouse, the keyboard and the gamepad (navigation, then accept) click it, and On Link Clicked gets its id. A link is a widget in the text, so it does not break across lines. <icon id="Coin"/> draws an icon of the theme (its Icons list), centred on the line and as tall as the untagged text's size, keeping its own colours. size="24.5" or size="Icon.Lg" sets its height in pixels, color="Error" tints it. An icon the theme does not have is drawn as a grey 24x24 checkerboard and logged.

## Settings

- `Style: PrismTextStyle`: A shared design: its text style and colour are used instead of the settings below (its effects are not).
- `Typography: Name = Body.Medium {if Style == nullptr}`: Text style of the theme for untagged text. None leaves the widget's own default style as it is.
- `ColorMode: EPrismTextColorMode(Theme|Custom|Inherit|Gradient) = Theme {if Style == nullptr}`: Colour of untagged text. Gradient is not drawn on rich text: it takes the theme colour.
- `TextColor: PrismColor {if Style == nullptr && ColorMode == EPrismTextColorMode::Custom}`
- `LinkLook: PrismInteractiveLook`: How links (<a id="...">) look: their text colour per state comes from the look's content colours, on its shape.
- `bUnderlineLinks: bool = true`: Draws a line under links, in their colour.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Events

- `OnLinkClicked(LinkId: Name)`: A link was clicked: its id attribute (<a id="help">).

## Functions

- `SetLinkLook(InLook: PrismInteractiveLook)`: Sets how links look in each state. Links already shown take it when the text is laid out again (SetText, a theme change).
- `SetTextColor(InColor: PrismColor)`: Sets a colour of its own for untagged text (and switches the colour mode to Custom).
- `SetTextStyle(InStyle: PrismTextStyle)`: (Not SetStyle: CommonUI has one for its own style class.) Uses a Text Style asset's text style and colour instead of this widget's own (not its effects). Null goes back to its own.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetTypography(InTypography: Name)`: Switches the style of untagged text (a Typography token of the theme). A Text Style asset, when set, takes precedence.
- `GetLinkLook() -> PrismInteractiveLook`, `GetTextStyle() -> PrismTextStyle`, `GetTypography() -> Name`, `SetColorMode(InColorMode: EPrismTextColorMode(Theme|Custom|Inherit|Gradient))`
