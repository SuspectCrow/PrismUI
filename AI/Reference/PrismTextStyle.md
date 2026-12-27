# PrismTextStyle

Parent: PrismStyleAsset (its page has the inherited settings)

The design of a text: its text style token, colour, shadows and material. Assign one asset to many Prism Texts (all the screen titles, say) and edit it once.

## Settings

- `Typography: Name = Body.Medium`: Text style of the theme (font, size, line height, letter spacing). None leaves the text's font as it is.
- `ColorMode: EPrismTextColorMode(Theme|Custom|Inherit|Gradient) = Theme`
- `TextColor: PrismColor {if ColorMode == EPrismTextColorMode::Custom}`
- `TextGradient: PrismGradient {if ColorMode == EPrismTextColorMode::Gradient}`: The gradient the letters are drawn with, over the whole text box. It replaces the Material of the effects.
- `Effects: PrismTextEffects`
