# PrismShapeAppearance

Everything a shape draws: fills, corner radii, strokes, shadows and background blur. This is the one visual description shared by every Prism widget. A button background, a progress track, an input frame and a card are all this struct, drawn by the same renderer.

## Settings

- `Fills: Array<PrismFill>`: Fill layers, bottom to top. Several layers stack: a colour, a gradient overlay, a noise texture.
- `CornerRadius: PrismCornerRadius`
- `CornerShape: EPrismCornerShape(Round|Cut|Smooth) = Round`: The outline of all four corners. A corner with radius 0 is square whatever this says.
- `CornerSmoothing: float = 0.6 [0..1] {if CornerShape == EPrismCornerShape::Smooth}`: How far the corners ease into the sides: 0 is a circle's arc, 0.6 what Figma calls iOS. A side too short for it gets less, so a full radius stays a half circle.
- `Strokes: Array<PrismStroke>`: Strokes, bottom to top. Each has its own alignment, thickness, colour and opacity.
- `ShadowPreset: Name`: Shadow preset from the theme (for example Shadow.Md). Its layers are drawn under the Shadows listed below.
- `Shadows: Array<PrismShadow>`: Drop and inner shadows. The first one is on top, as in Figma.
- `BackgroundBlur: float [0..]`: Blurs whatever is behind the shape (Figma's background blur), following the corner radii. 0 turns it off. Each blurred shape costs an extra pass over its area: use it for a few panels, not for list rows.
- `Opacity: float = 1 [0..1]`: Multiplies the alpha of everything the shape draws. Children are not affected.
- `ColorAdjust: PrismColorAdjust`: Changes the colours of the fills and strokes: lighter, darker, greyer, another hue or toward a tint. Shadows and the content's colour are left alone, and an image fill changes only its tint, not the texture's own colours.
- `bShowShadowBehindTransparentAreas: bool`: Off: a drop shadow is cut out under the shape (the Figma and CSS default). On: it shows through translucent fills.
