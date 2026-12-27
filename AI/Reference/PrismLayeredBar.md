# PrismLayeredBar

Parent: Widget (engine)

One bar that shows a value with the things that change it: health with the part poison will take, a maximum lowered by hunger, the damage just taken fading out behind the fill. The layers and their looks come from the style (or the widget's own Look); the game only sets numbers by layer name, in its own units against Max. The bar knows nothing of health or poison. Nothing ticks at rest.

## Settings

- `Style: PrismLayeredBarStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismLayeredBarLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `Max: float = 100 [0..]`: The value a full bar stands for.
- `Values: Map<Name, float>`: Layer values by layer name, in game units. Set here to preview the bar in the designer.
- `MarkerValues: Map<Name, float>`: Marker values by marker name, in game units. Set here to preview the markers in the designer.
- `Direction: EPrismProgressDirection(LeftToRight|RightToLeft|BottomToTop|TopToBottom) = LeftToRight`
- `Segments: int32 = 1 [1..]`: Cuts the bar into this many equal pieces. 1 is a plain bar.
- `Length: float = 200 [0..]`: The length the bar asks for along its axis. A Fill slot stretches it.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `GetLayerValue(Layer: Name) -> float`: The value last set for a layer, in game units. 0 for a layer never set.
- `GetMarkerValue(Marker: Name) -> float`: The value last set for a marker, in game units. 0 for a marker never set.
- `SetLayerValue(Layer: Name, Value: float, bAnimate: bool)`: Sets a layer's value in game units (0 to Max): a Fill's value, an Attached or Cap layer's length. The layer moves there with its transition unless bAnimate is false. Trail layers take no value: they follow their target.
- `SetMarkerValue(Marker: Name, Value: float)`: Places a named marker at a value in game units (0 to Max). 0 or less hides it.
- `SetMax(InMax: float)`: The value a full bar stands for. Every layer value is measured against it.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `GetMax() -> float`, `SetDirection(InDirection: EPrismProgressDirection(LeftToRight|RightToLeft|BottomToTop|TopToBottom))`, `SetLook(InLook: PrismLayeredBarLook)`, `SetSegments(InSegments: int32)`, `SetStyle(InStyle: PrismLayeredBarStyle)`
