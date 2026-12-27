# PrismGradientPreset

Parent: PrismStyleAsset (its page has the inherited settings)

A gradient's colours, shared: the stops and how they blend. Fills and text gradients that use it take its colours and keep their own type, angle, centre and radius, so one palette can run in any direction. Editing it updates every widget that uses it right away, as other style assets do.

## Settings

- `Stops: Array<PrismGradientStop>`: The colours, each a theme token or a value, and where they sit: 0 is the start of the gradient, 1 the end.
- `bBlendLikeFigma: bool = true`: On: blend the colours the way Figma and CSS do (in sRGB). Off: blend in linear light.
