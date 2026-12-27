# PrismColor

A colour that is either a theme token or a fixed value. With a token set, the colour follows the theme: switch the theme and every widget using the token changes. Opacity multiplies the alpha in both cases, so "Primary at 30%" needs no token of its own.

## Settings

- `Token: Name`: Theme colour token (for example Primary or Text.Primary). None uses Value.
- `Value: LinearColor`: Used when no token is set, or when the theme does not define the token.
- `Opacity: float = 1 [0..1]`: Multiplies the alpha of the token or the value.
