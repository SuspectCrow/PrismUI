# PrismColorAdjust

Changes the colours a shape already has instead of naming new ones: lighter, darker, greyer, another hue, or mixed toward a colour. A state such as Hovered can then say "a little lighter" and work on any colour. The default changes nothing.

## Settings

- `Brightness: PrismScalar`: -1 to 1: above 0 mixes toward white, below 0 toward black. A theme number token lets each theme pick the direction, so one style can lighten on a dark theme and darken on a light one.
- `Saturation: float = 1 [0..]`: Multiplies the saturation: 1 keeps it, 0 is grey, above 1 is more vivid.
- `HueShift: float`: Degrees around the colour wheel.
- `Tint: PrismColor`: Colour mixed in last, by Tint Amount. Its opacity scales the amount.
- `TintAmount: float [0..1]`: 0 to 1: how far the colour moves toward the tint.
