# PrismLook

The look of a widget in one state: its shape, the colour of its content and a render transform.

## Settings

- `Shape: PrismShapeAppearance`: The background: fills, corner radii, strokes and shadows.
- `bSetContentColor: bool`
- `ContentColor: PrismColor {if bSetContentColor}`: Colour of the text and icons inside. Prism Text widgets set to "Inherit" follow it.
- `Scale: float = 1 [0..]`: Size multiplier around the centre. It does not change layout, so neighbours stay where they are.
- `Translation: Vector2D`
- `Rotation: float`: Degrees, clockwise.
