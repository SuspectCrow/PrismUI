# PrismShape

Parent: PrismShapeBase (its page has the inherited settings)

A shape with one optional child: background, card, panel, divider, image frame. Draws fills (colour, gradient, image), per-corner radii, any number of strokes (inside, centre, outside, per side), drop and inner shadows and background blur, all in one widget with no material. Size limits are built in, so it does not need a Size Box around it.

## Settings

- `Style: PrismShapeStyle`: A shared look. When set, it is used instead of the Appearance below.
- `Appearance: PrismShapeAppearance {if Style == nullptr}`: This widget's own look. Used when no Style asset is set.

## Functions

- `SetFillColor(InColor: PrismColor)`: Replaces the fills with one colour. The quick way to recolour a simple shape at runtime.
- `GetAppearance() -> PrismShapeAppearance`, `GetStyle() -> PrismShapeStyle`, `SetAppearance(InAppearance: PrismShapeAppearance)`, `SetStyle(InStyle: PrismShapeStyle)`
