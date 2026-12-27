# PrismTextShadow

One shadow of a text, as in CSS text-shadow: its kind, where it sits, how soft it is and its colour.

## Settings

- `bVisible: bool = true`: Off: the shadow is not drawn, but it still keeps the text's shadow layer, so it can be switched on at run time.
- `Type: EPrismTextShadowType(Drop|Inner|Long) = Drop`: Drop: under and around the letters. Inner: inside them, fading in from their edges. Long: a flat shadow stretching away from them. Every kind except a hard Drop is drawn from a texture of the letters, made again only when the text, its size or the shadow's shape changes.
- `Offset: Vector2D {if Type != EPrismTextShadowType::Long}`: Where the shadow sits relative to the text. Inner: it shades the letters' edge on the other side (moved down, their top edge, as engraved text lit from above).
- `Blur: float [0..64]`: How far the shadow spreads out softly, as Figma's and CSS's blur (a Gaussian blur of half this deviation). 0 is a hard edge. A blurred shadow is drawn from a blurred texture of the text; shadows of one kind with the same blur and spread share it.
- `Spread: float [0..64] {if Type == EPrismTextShadowType::Drop}`: Grows the letters' shadow by this much before it is blurred, as a shape shadow's spread: a thicker glow, or with no blur a hard outline behind the letters. A shadow with spread is drawn from a texture, as a blurred one is.
- `Angle: float = 135 {if Type == EPrismTextShadowType::Long}`: Long: the direction the shadow stretches in, in degrees as in CSS: 90 is right, 180 down, 135 down and right.
- `Length: float = 24 [0..256] {if Type == EPrismTextShadowType::Long}`: Long: how far the shadow stretches from the letters.
- `Fade: float = 1 [0..1] {if Type == EPrismTextShadowType::Long}`: Long: 0 keeps the shadow solid to its end (extruded, 3D letters); 1 fades it out completely by its end.
- `Color: PrismColor`: The shadow's colour and opacity. A glow is a shadow with no offset, some blur and a light colour.
