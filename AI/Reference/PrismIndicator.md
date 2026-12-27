# PrismIndicator

Parent: PrismStateShape (its page has the inherited settings)

The part of a check box, radio button or switch that shows "on": a small shape with a mark inside it. It is a Prism State Shape, so the box or track has looks per state and animates between them. The Selected state also turns the mark on: the check draws itself, the dot grows, the thumb slides. The mark takes the look's content colour. Prism Check Box, Switch and Radio Button each contain one. Use it by itself in a Blueprint-made entry (a list row, a settings line) and drive it with Set State, like any state shape.

## Settings

- `Kind: EPrismIndicatorKind(Check|Radio|Switch|Chevron) = Check`
- `ToggleStyle: PrismToggleStyle`: A shared design: the look, the size and the mark, with icons if wanted. It comes before the Style and the Look here, and before the Size. A Prism Check Box, Switch or Radio Button around this gives it its own Prism Style.

## Functions

- `SetKind(InKind: EPrismIndicatorKind(Check|Radio|Switch|Chevron))`: Switches between check, radio and switch, and takes that kind's built-in look and size.
- `SetToggleStyle(InStyle: PrismToggleStyle)`: Uses a style asset for the look, the size and the mark. Null goes back to the indicator's own Style or Look.
- `GetKind() -> EPrismIndicatorKind(Check|Radio|Switch|Chevron)`, `GetToggleStyle() -> PrismToggleStyle`
