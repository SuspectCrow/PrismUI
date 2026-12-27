# PrismFill

One fill layer of a shape: a colour, a gradient or an image. Also used as the colour of a stroke.

## Settings

- `bVisible: bool = true`
- `Type: EPrismFillType(Solid|LinearGradient|RadialGradient|AngularGradient|Image) = Solid`
- `Color: PrismColor {if Type == EPrismFillType::Solid || Type == EPrismFillType::Image}`: The fill colour, or the tint of an image.
- `Stops: Array<PrismGradientStop> {if Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient}`
- `Preset: PrismGradientPreset {if Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient}`: Shared colours: when set, its stops and blend are drawn instead of the ones here. Type and angle stay this fill's.
- `GradientToken: Name {if Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient}`: A gradient of the theme (for example Gradient.Hero), drawn instead of the preset and the stops here. A theme that does not have it leaves them. Type and angle stay this fill's.
- `Angle: float = 180 {if Type == EPrismFillType::LinearGradient || Type == EPrismFillType::AngularGradient}`: Linear: the direction (0 = up, 90 = right, 180 = down, as in CSS). Angular: where the sweep starts.
- `Center: Vector2D {if Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient}`: Centre of a radial or angular gradient: 0,0 is the top-left of the shape, 1,1 the bottom-right.
- `Radius: Vector2D {if Type == EPrismFillType::RadialGradient}`: Radius of a radial gradient as a share of the shape's width and height.
- `bBlendLikeFigma: bool = true {if Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient}`: On: blend gradient colours the way Figma and CSS do (in sRGB). Off: blend in linear light.
- `Image: SlateBrush {if Type == EPrismFillType::Image}`: A texture or a UI material. It is clipped to the shape, rounded corners included.
- `ImageFit: EPrismImageFit(Fill|Fit|Stretch|Tile|NineSlice) = Fill {if Type == EPrismFillType::Image}`
- `Slice: Margin {if Type == EPrismFillType::Image && ImageFit == EPrismImageFit::NineSlice}`: How far the image's frame reaches in from each side, in the units of the image's Image Size. The four corners between these lines keep their size; a shape too small for them makes all four smaller alike.
- `Opacity: float = 1 [0..1]`: Multiplies the alpha of the whole layer.
- `Padding: PrismPadding`: Draws this layer that far in from the shape's edges, so it covers less than the whole shape: an inner bar in a frame, an inset highlight. Gradients and images span the smaller area. Values below 0 draw it past the edges, for a marker that sticks out or a second plate behind the first; it takes no room from the layout. A stroke's colour ignores it.
- `bOverrideCornerRadius: bool`
- `CornerRadius: PrismCornerRadius {if bOverrideCornerRadius}`: This layer's own corners. Off: the shape's corners, made smaller by the padding so the gap along the edge stays even. A stroke's colour ignores it.
