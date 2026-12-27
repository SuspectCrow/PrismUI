# PrismCornerRadius

Corner radii. A corner takes its own token, else the token for all four, else its value.

## Settings

- `Token: Name`: Theme number token applied to all four corners (for example Radius.Md). None uses Radii.
- `Radii: Vector4`: Top-left, top-right, bottom-right, bottom-left. A radius larger than the shape allows is reduced to fit.
- `CornerTokens: PrismCornerTokens`: A token for one corner only. It comes before Token and Radii; None leaves the corner to them.
