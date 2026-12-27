# PrismLookOverride

What one interaction state changes. Tick only what differs: everything else stays as the states below it left it. "Hovered" is then usually one ticked box (the fill) instead of a second copy of the whole look.

## Settings

- `bOverrideFills: bool`
- `Fills: Array<PrismFill> {if bOverrideFills}`
- `bOverrideStrokes: bool`
- `Strokes: Array<PrismStroke> {if bOverrideStrokes}`: Replaces the strokes.
- `AddedStrokes: Array<PrismStroke>`: Strokes added on top of the ones already there. This is how a focus ring is made.
- `bOverrideShadows: bool`
- `ShadowPreset: Name {if bOverrideShadows}`: Replaces the shadow preset and the shadow list.
- `Shadows: Array<PrismShadow> {if bOverrideShadows}`
- `bOverrideCornerRadius: bool`
- `CornerRadius: PrismCornerRadius {if bOverrideCornerRadius}`
- `bOverrideOpacity: bool`
- `Opacity: float = 1 [0..1] {if bOverrideOpacity}`: Opacity of the shape (not of its content).
- `bOverrideContentColor: bool`
- `ContentColor: PrismColor {if bOverrideContentColor}`
- `bOverrideScale: bool`
- `Scale: float = 1 [0..] {if bOverrideScale}`
- `bOverrideTranslation: bool`
- `Translation: Vector2D {if bOverrideTranslation}`
- `bOverrideRotation: bool`
- `Rotation: float {if bOverrideRotation}`
- `ColorAdjust: PrismColorAdjust`: Changes the colours of the fills and strokes this state ends up with, for example a little lighter on hover or grey when disabled. Unlike the overrides above it does not replace what the states below set: the adjustments of every active state add up (brightness and hue add, saturation multiplies, the latest tint wins).
