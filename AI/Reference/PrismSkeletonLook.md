# PrismSkeletonLook

The design of a skeleton block: its colours, corners and motion.

## Settings

- `Color: PrismColor`: The block's colour at rest.
- `HighlightColor: PrismColor`: The colour of the shimmer's light at its brightest, or of the pulse at its peak.
- `CornerRadius: PrismCornerRadius`: Corners of a Rounded block. A Circle block ignores it.
- `Motion: EPrismSkeletonMotion(Shimmer|Pulse|None) = Shimmer`
- `CycleTime: float = 1.4 [0.2..] {if Motion != EPrismSkeletonMotion::None}`: Seconds for one sweep of the shimmer across the screen, or one pulse.
- `ShimmerWidth: float = 240 [8..] {if Motion == EPrismSkeletonMotion::Shimmer}`: Width of the shimmer's light, in Slate units.
