# PrismBadgeLook

The design of a Prism Badge: the pill behind the count, the count's text, and the dot's size.

## Settings

- `Background: PrismShapeAppearance`: The pill behind the count, and the dot. A stroke in the colour behind the badge cuts it out of what it sits on.
- `Padding: Margin`: Space between the pill's edge and the count.
- `PaddingTokens: PrismSideTokens`: A theme number token for each side of Padding. It comes before the number; a side with None keeps its number.
- `MinSize: PrismScalar`: The pill is at least this wide and tall, so one digit makes a circle.
- `Typography: Name = Label.Small`
- `TextColor: PrismColor`
- `DotSize: PrismScalar`: Width and height of the dot (Show As Dot).
