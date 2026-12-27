# PrismBadge

Parent: Widget (engine)

A small mark on something that has news: how many (unread messages, new items) or just a dot. At 0 it is collapsed: hidden, and its room and its slot's padding given up. It never takes clicks and never stretches, whatever its slot says. To put it on the corner of a button, place both in an Overlay.

## Settings

- `Style: PrismBadgeStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismBadgeLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `Count: int32 [0..]`: How many there are. 0 hides the badge in the game; the designer still shows it. A view model can bind to it.
- `MaxCount: int32 = 99 [1..] {if !bShowAsDot}`: The largest number written out: above it the badge shows this number and a plus, such as 99+.
- `bShowAsDot: bool`: A dot instead of the number, for news that is not worth counting. Count still hides it at 0.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `SetCount(InCount: int32)`: Sets how many there are. 0 hides the badge, the dot too.
- `SetMaxCount(InMaxCount: int32)`: The largest number written out: above it the badge shows this number and a plus, such as 99+.
- `SetShowAsDot(bInShowAsDot: bool)`: On: a dot instead of the number.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `GetCount() -> int32`, `SetLook(InLook: PrismBadgeLook)`, `SetStyle(InStyle: PrismBadgeStyle)`
