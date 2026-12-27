# PrismTransition

How a widget moves from one look to the next: hover in, press, select, theme switch. The same struct is used by every Prism widget, so motion is tuned in one place (usually the theme's Duration.* and Easing.* tokens).

## Settings

- `Duration: PrismScalar`: How long the change takes, in seconds. Usually a Duration.* token. 0 switches at once.
- `Easing: Name = Easing.Standard`: Easing token of the theme (Easing.Standard...). None uses the Curve below.
- `Curve: PrismEasingCurve`: Used when no easing token is set, or when the theme does not define the token.
- `Delay: float [0..]`: Seconds to wait before the change starts.
