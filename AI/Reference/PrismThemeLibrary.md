# PrismThemeLibrary

Parent: BlueprintFunctionLibrary (engine)

Blueprint access to themes and tokens, plus the token lists the details panel shows in its dropdowns.

## Functions

- `ColorFromHex(Hex: String) -> LinearColor`: Converts a hex colour as shown in Figma (#RRGGBB or #RRGGBBAA) to a linear colour. Figma hex values are sRGB; typing the same numbers into a linear colour's RGB fields gives a different colour.
- `ColorToHex(Color: LinearColor) -> String`: The sRGB hex form (#RRGGBBAA) of a linear colour, for comparing against Figma.
- `GetBuiltInButtonLook(Variant: EPrismButtonVariant(Primary|Secondary|Outline|Ghost|Danger|Tab)) -> PrismInteractiveLook`: The look a button Variant has from code: a start for a button style of your own.
- `GetBuiltInTheme(bLight: bool) -> PrismTheme`: The built-in dark theme, or its light variant. Useful for a quick light/dark switch before theme assets exist.
- `GetTextScale() -> float`: The text size the player wants, for a layout of your own that has to make room for it.
- `GetThemeColor(Widget: Widget, Token: Name, Fallback: LinearColor) -> LinearColor`: A colour token of the widget's theme. Returns Fallback when the theme does not define it.
- `GetThemeNumber(Widget: Widget, Token: Name, Fallback: float) -> float`: A number token (spacing, radius, duration...) of the widget's theme.
- `GetWidgetTheme(Widget: Widget) -> PrismTheme`: The theme a widget uses: an override on it or an ancestor, its player's theme, the game's theme. Never null.
- `IsMotionReduced() -> bool`: Whether the player wants reduced motion: ask before playing an animation of your own.
- `PlayThemeSound(Widget: Widget, Token: Name)`: Plays a sound of the widget's theme (Sound.Error, Sound.Notify, Sound.Back...), also while the game is paused. Prism widgets play their own; this is for what only the game knows: a purchase refused, a message, a screen closed. Silent when the theme does not have the sound.
- `ResolveColor(Widget: Widget, Color: PrismColor) -> LinearColor`: Resolves a colour (token or fixed value) with the widget's theme.
- `SetActiveTheme(WorldContextObject: Object, Theme: PrismTheme)`: Switches the theme of the whole game.
- `SetPlayerTheme(Player: LocalPlayer, Theme: PrismTheme)`: Gives one local player their own theme (split-screen). A null theme removes it.
- `SetReducedMotion(bReduced: bool)`: Reduced motion, for an accessibility setting: every Prism widget changes at once, spinners turn slowly and skeletons stand still. One switch for the whole game; it is the console variable Prism.ReducedMotion, which is not saved.
- `SetTextScale(Scale: float)`: The size of every text that has a text style of the theme, for an accessibility setting: 1 is the theme's own, 1.5 half as large again (0.5 to 2). One value for the whole game; it is the console variable Prism.TextScale, which is not saved.
- `GetActiveTheme(WorldContextObject: Object) -> PrismTheme`
