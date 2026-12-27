# PrismShadow

One shadow of a shape. The values mean what they mean in Figma and in CSS box-shadow.

## Settings

- `bVisible: bool = true`
- `Type: EPrismShadowType(Drop|Inner) = Drop`
- `Offset: Vector2D`
- `Blur: float = 8 [0..]`: Blur radius. 0 gives a hard-edged shadow.
- `Spread: float`: Grows the shadow (drop) or thickens it (inner) before it is blurred.
- `Color: PrismColor`
