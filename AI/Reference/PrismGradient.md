# PrismGradient

A gradient by itself, for what is not a shape: a Prism Text's letters in its Gradient colour mode. The same stops, blend and geometry as a shape's gradient fill, laid over the text's whole box.

## Settings

- `Type: EPrismGradientType(Linear|Radial|Angular) = Linear`
- `Stops: Array<PrismGradientStop>`: The colours, each a theme token or a value, and where they sit: 0 is the start of the gradient, 1 the end.
- `Preset: PrismGradientPreset`: Shared colours: when set, its stops and blend are drawn instead of the ones here. Type and angle stay this gradient's.
- `GradientToken: Name`: A gradient of the theme (for example Gradient.Hero), drawn instead of the preset and the stops here. A theme that does not have it leaves them. Type and angle stay this gradient's.
- `Angle: float = 180 {if Type != EPrismGradientType::Radial}`: Linear: the direction (0 = up, 90 = right, 180 = down, as in CSS). Angular: where the sweep starts.
- `Center: Vector2D {if Type != EPrismGradientType::Linear}`: Centre of a radial or angular gradient: 0,0 is the top-left of the box, 1,1 the bottom-right.
- `Radius: Vector2D {if Type == EPrismGradientType::Radial}`: Radius of a radial gradient as a share of the box's width and height.
- `bBlendLikeFigma: bool = true`: On: blend the colours the way Figma and CSS do (in sRGB). Off: blend in linear light.
