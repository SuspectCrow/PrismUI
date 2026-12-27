# PrismBarLayer

One layer of a Prism Layered Bar: what range of the bar it covers and how it looks.

## Settings

- `Name: Name`: The name the game sets this layer's value with (Set Layer Value). Unique within the bar.
- `Kind: EPrismBarLayerKind(Fill|Attached|Cap|Trail) = Fill`
- `Target: Name {if Kind == EPrismBarLayerKind::Attached || Kind == EPrismBarLayerKind::Trail}`: The layer this one is measured from. Attached: a Fill or an Attached layer earlier in the list. Trail: a Fill or an Attached layer.
- `Side: EPrismBarAttachSide(Inward|Outward) = Inward {if Kind == EPrismBarLayerKind::Attached}`
- `bOwnShape: bool`: Off: the layer is cut out of a shape as long as the bar, so rounded ends stay round only at the bar's ends and neighbouring layers meet edge to edge. Give the Look the track's corner radii (less the fill padding). On: the layer is a shape of its own, the size of its range, with the bar's Layer Gap between it and its neighbours.
- `Look: PrismShapeAppearance`: Fills, corner radii, strokes and shadows of the layer. For stripes, add an Image fill with T_PrismStripes, Image Fit Tile, over a colour.
- `Icon: SlateBrush`: An icon centred on the layer's range, shown while the range is not empty. No image: no icon. Its size is the brush's Image Size.
- `IconColor: PrismColor`
- `IconPlacement: EPrismBarIconPlacement(Above|Below|Inside) = Above`
- `bPulse: bool`: The layer's opacity rises and falls while it is visible (poison throbbing). The bar keeps a timer running meanwhile.
- `PulseMinOpacity: float = 0.4 [0..1] {if bPulse}`: Lowest opacity of the pulse, 0 to 1.
- `PulsePeriod: float = 1 [0.05..] {if bPulse}`: Seconds for one pulse, from full to lowest and back.
- `ValueTransition: PrismTransition {if Kind != EPrismBarLayerKind::Trail}`: How the layer moves to a new value.
- `TrailDelay: float = 0.5 [0..] {if Kind == EPrismBarLayerKind::Trail}`: Seconds the trail waits after its target last shrank before it starts to catch up.
- `TrailSpeed: float = 0.5 [0.01..] {if Kind == EPrismBarLayerKind::Trail}`: How fast the trail catches up, in lengths of the whole bar per second.
