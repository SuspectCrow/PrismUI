# PrismSpinnerLook

The design of a spinner: what it draws, its size, colours and speed.

## Settings

- `Kind: EPrismSpinnerKind(Ring|Dots|Outline|Bar) = Ring`
- `Color: PrismColor`: The moving part.
- `TrackColor: PrismColor`: Ring, Outline, Bar: the still full path behind the moving piece. Opacity 0 hides it.
- `bUseContentColor: bool`: Takes the content colour of the widget it sits in (a button's label colour, which follows the button's states) instead of Color. The track then uses that colour at Track Color's opacity.
- `Size: PrismScalar {if Kind == EPrismSpinnerKind::Ring || Kind == EPrismSpinnerKind::Outline}`: Ring: width and height (the circle's diameter). Outline: width.
- `Height: PrismScalar {if Kind == EPrismSpinnerKind::Outline}`: Outline: height. Different from Size for a rectangle or a stretched polygon.
- `BarLength: PrismScalar {if Kind == EPrismSpinnerKind::Bar}`: Bar: length of the bar, end to end. Its height is Thickness, plus the wave or the bend.
- `BarShape: EPrismBarShape(Straight|Wave|Arc) = Straight {if Kind == EPrismSpinnerKind::Bar}`
- `WaveHeight: PrismScalar {if Kind == EPrismSpinnerKind::Bar && BarShape == EPrismBarShape::Wave}`: Bar Wave: how far the line goes up and down from its middle.
- `WaveCount: float = 2 [0.5..20] {if Kind == EPrismSpinnerKind::Bar && BarShape == EPrismBarShape::Wave}`: Bar Wave: whole waves from end to end.
- `Bend: PrismScalar {if Kind == EPrismSpinnerKind::Bar && BarShape == EPrismBarShape::Arc}`: Bar Arc: how far the middle rises above the ends; negative dips below them.
- `Thickness: PrismScalar {if Kind != EPrismSpinnerKind::Dots}`: Ring, Outline: width of the line. Bar: height of the bar.
- `OutlineShape: EPrismOutlineShape(Rectangle|Polygon) = Rectangle {if Kind == EPrismSpinnerKind::Outline}`
- `CornerRadius: PrismScalar {if Kind == EPrismSpinnerKind::Outline}`: Outline: how round the corners are. A radius larger than a corner allows is reduced to fit.
- `Sides: int32 = 5 [3..12] {if Kind == EPrismSpinnerKind::Outline && OutlineShape == EPrismOutlineShape::Polygon}`: Outline Polygon: the number of sides (5 is a pentagon).
- `Rotation: float {if Kind == EPrismSpinnerKind::Outline && OutlineShape == EPrismOutlineShape::Polygon}`: Outline Polygon: degrees clockwise. At 0 a corner points up.
- `ArcLength: float = 0.28 [0.05..0.95] {if Kind != EPrismSpinnerKind::Dots}`: Ring, Outline, Bar: each moving piece's share of the path (its longest, when it grows). On a ring or an outline the pieces never touch: with several, it is held below each one's share of the lap.
- `ArcCount: int32 = 1 [1..6] {if Kind != EPrismSpinnerKind::Dots}`: Ring, Outline, Bar: how many pieces move. Around a ring or an outline they are evenly spaced; along a bar they follow each other.
- `ArcGap: float = 0.1 [0..1] {if Kind == EPrismSpinnerKind::Bar && ArcCount > 1}`: Bar with several pieces: the space between two, as a share of the bar.
- `ArcMotion: EPrismArcMotion(Fixed|Grow) = Fixed {if Kind != EPrismSpinnerKind::Dots}`
- `MinArcLength: float = 0.05 [0.01..0.95] {if Kind != EPrismSpinnerKind::Dots && ArcMotion == EPrismArcMotion::Grow}`: Grow: the piece's shortest share of the path.
- `GrowCycleTime: float = 1.4 [0.1..] {if Kind != EPrismSpinnerKind::Dots && ArcMotion == EPrismArcMotion::Grow}`: Grow: seconds for the piece to grow and shrink back once.
- `bRoundCaps: bool {if Kind != EPrismSpinnerKind::Dots}`: Ring, Outline, Bar: round ends on the moving piece, and on the bar.
- `RevolutionTime: float = 0.8 [0.1..] {if Kind != EPrismSpinnerKind::Dots}`: Ring, Outline: seconds for one lap. Bar: seconds for the piece to cross the bar once.
- `DotCount: int32 = 3 [2..7] {if Kind == EPrismSpinnerKind::Dots}`: Dots: how many. However many, they light up in one wave per round.
- `DotSize: PrismScalar {if Kind == EPrismSpinnerKind::Dots}`: Dots: width and height of one dot.
- `DotGap: PrismScalar {if Kind == EPrismSpinnerKind::Dots}`: Dots: space between two dots.
- `DotMotion: EPrismDotsMotion(Bounce|Fade) = Bounce {if Kind == EPrismSpinnerKind::Dots}`
- `CycleTime: float = 1.05 [0.1..] {if Kind == EPrismSpinnerKind::Dots}`: Dots: seconds for one round, from the first dot lighting up to it lighting up again.
