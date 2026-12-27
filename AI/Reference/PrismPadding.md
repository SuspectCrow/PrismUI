# PrismPadding

Space on each side. A side takes its own token, else the token for all four, else its value.

## Settings

- `Token: Name`: Theme number token applied to all four sides (for example Spacing.1). None uses Values.
- `Values: Margin`: Left, top, right, bottom, in pixels. A value below 0 reaches out past that side instead of in from it.
- `SideTokens: PrismSideTokens`: A token for one side only. It comes before Token and Values; None leaves the side to them.
