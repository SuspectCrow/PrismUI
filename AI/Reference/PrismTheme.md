# PrismTheme

Parent: DataAsset (engine)

A theme: every design value of the UI in one asset. Widgets and style assets refer to values by token name, so switching the theme (or editing it) changes everything that uses the token. It can name whole widget styles as well, and so change shapes with its colours. A theme can have a parent: values it does not define come from the parent. A dark theme is then just a light theme's child that overrides the colours.

## Settings

- `DisplayName: Text`: Name shown to players and in tools.
- `Parent: PrismTheme`: Values this theme does not define are looked up here.
- `Colors: Map<Name, LinearColor>`: Semantic colours: Primary, Surface, Text.Primary, Border, Error... Alpha is part of the colour.
- `ColorAliases: Map<Name, Name>`: Colours that take another token's value: Primary = Blue.500, Button.Background = Primary. The other can be an alias too. It is looked up from the active theme down, so a child theme that changes Blue.500 changes everything that leads to it. A name that is also in Colors of the same theme keeps the value there.
- `Fonts: Map<Name, PrismFontFamily>`: Font families: Primary, Secondary, Display, Monospace, Fallback.
- `Typography: Map<Name, PrismTypography>`: Text styles: Heading.Large, Body.Medium, Label.Small...
- `Numbers: Map<Name, float>`: Every numeric token, grouped by name prefix: Spacing.*, Radius.*, Border.*, Opacity.*, Icon.*, Blur.* and Duration.* (seconds).
- `NumberAliases: Map<Name, Name>`: Numbers that take another token's value: Radius.Button = Radius.Md. They work as Color Aliases do.
- `Shadows: Map<Name, PrismShadowPreset>`: Shadow presets: Shadow.Sm, Shadow.Md, Shadow.Lg...
- `Gradients: Map<Name, Soft<PrismGradientPreset>>`: Gradients by name (Gradient.Hero...), a Prism Gradient Preset each, for the Gradient Token of a fill or a text gradient. Another theme can give the same name other colours. Loaded when a theme that uses them becomes active, as fonts are.
- `Easings: Map<Name, PrismEasingCurve>`: Easing curves: Easing.Standard, Easing.Emphasized...
- `Icons: Map<Name, Soft<Object>>`: Icons by name (Coin, Warning...), a texture or a User Interface material each, for Prism Icon, Prism Button's icons and Prism Rich Text's <icon id="Coin"/>. Loaded when a theme that uses them becomes active, as fonts are.
- `KeyGlyphs: Soft<PrismKeyGlyphs>`: What keys are called and their icons while this theme is active, for Prism Key Hint, Key Selector and Action Bar. Empty: the parent theme's, then the one in Project Settings > Prism UI. The asset is used whole: a key it does not list gets the engine's short name.
- `Sounds: Map<Name, Soft<SoundBase>>`: UI sounds: Sound.Hover, Sound.Click, Sound.Back, Sound.Toggle, Sound.Tick, Sound.Error, Sound.Open, Sound.Close, Sound.Notify, and any of your own for Play Theme Sound. One that is missing or empty makes no sound. Loaded when a theme that uses them becomes active, as fonts are.
- `Styles: Map<Name, Soft<PrismStyleAsset>>`: Styles by name, any Prism style asset each. Some names are defaults, used by every widget that has no style of its own: CheckBox.Default, Switch.Default, RadioButton.Default, Select.Default, Section.Default, Dialog.Default, Menu.Default, Tooltip.Default, Carousel.Default, NumberBox.Default, Drag.Default, and for a Prism Button the one of its Variant: Button.Primary, Button.Secondary, Button.Outline, Button.Ghost, Button.Danger, Button.Tab. A default the theme does not have, or has without an asset, leaves the widget its built-in design. Any other name is used by the widgets that ask for it, with their Style Name or a button's Variant Name. Another theme can give the same name another asset, and so another shape. Loaded when a theme that uses them becomes active, as fonts are.

## Functions

- `FindColor(Token: Name, out OutColor: LinearColor) -> bool`: Looks a colour up in this theme and its parents, through aliases. Returns false, leaving OutColor untouched, when it is not defined.
- `FindNumber(Token: Name, out OutValue: float) -> bool`, `GetColor(Token: Name, Fallback: LinearColor) -> LinearColor`, `GetNumber(Token: Name, Fallback: float) -> float`
