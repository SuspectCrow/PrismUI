# PrismToggleStyle

Parent: PrismStyleAsset (its page has the inherited settings)

The design of a check box, a switch or a radio button: the box or track with its looks per state, the mark inside it, and the label beside it. One asset for each of the three; Kind fills it with that control's built-in design to start from.

## Settings

- `Kind: EPrismIndicatorKind(Check|Radio|Switch|Chevron) = Check`: The control this style is for. Changing it replaces Look and Size with that control's built-in ones.
- `Look: PrismInteractiveLook`: The box, circle or track. Its Content Color is the colour of the mark, the dot or, without Set Thumb Color, the switch's thumb.
- `Size: Vector2D [0..]`: Width and height of the box, circle or track.
- `MarkIcon: Name {if Kind == EPrismIndicatorKind::Check || Kind == EPrismIndicatorKind::Radio}`: An icon of the theme in place of the check mark or the dot, in the mark's colour. None draws the built-in one. Icons are added in the theme asset, under Icons.
- `MarkIconSize: float = 0.7 [0..1] {if Kind == EPrismIndicatorKind::Check || Kind == EPrismIndicatorKind::Radio}`: Height of the Mark Icon as a share of the box.
- `ThumbInset: float = 2 [0..] {if Kind == EPrismIndicatorKind::Switch}`: Space between the switch's thumb and the edge of its track.
- `bSetThumbColor: bool {if Kind == EPrismIndicatorKind::Switch}`: Whether the thumb has a colour of its own. Off: it takes the Content Color of the Look, which can differ in each state.
- `ThumbColor: PrismColor {if Kind == EPrismIndicatorKind::Switch && bSetThumbColor}`: Colour of the thumb in every state. Opacity 0 leaves only the icon, so a picture of your own can be the thumb.
- `ThumbIconOn: Name {if Kind == EPrismIndicatorKind::Switch}`: An icon of the theme on the switch's thumb while it is on. It fades over to the other one as the thumb slides. Icons are added in the theme asset, under Icons.
- `ThumbIconOff: Name {if Kind == EPrismIndicatorKind::Switch}`: The icon on the thumb while the switch is off.
- `ThumbIconColor: PrismColor {if Kind == EPrismIndicatorKind::Switch}`
- `ThumbIconSize: float = 0.6 [0..] {if Kind == EPrismIndicatorKind::Switch}`: Height of the thumb's icons as a share of the thumb. Above 1 they reach beyond it, also over the edge of the track.
- `LabelTypography: Name = Body.Medium`: Text style of the label. It replaces the control's own Label Typography.
- `LabelColor: PrismColor`
- `LabelDisabledColor: PrismColor`
- `LabelSpacing: PrismScalar`: Space between the box and the label, in a control without a Blueprint.
- `bSetSounds: bool`: Whether the style also chooses the sounds. Off: each control keeps its own.
- `Sounds: PrismButtonSounds {if bSetSounds}`
