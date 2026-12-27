# PrismStateShape

Parent: PrismShapeBase (its page has the inherited settings)

A shape that changes its look with interaction state and animates between the looks. It does not watch the mouse itself: whoever owns the interaction tells it which states are active. Prism Button does that for its background; a CommonUI button, a list entry or a tab made in Blueprint can do the same from its hover, press and selection events (Set State). That keeps one look-and-animation system for every kind of control.

## Settings

- `Style: PrismInteractiveStyle`: A shared set of looks. When set, it is used instead of the Look below.
- `Look: PrismInteractiveLook {if Style == nullptr}`: This widget's own looks. Used when no Style asset is set.
- `PreviewStates: int32`: States to show in the designer, to check hover, press and the rest without running the game. Not used at runtime.

## Functions

- `SetState(State: EPrismWidgetState(Hovered|Pressed|Focused|Selected|Disabled|Loading|Error), bActive: bool, bAnimate: bool)`: Turns one state on or off. bAnimate false jumps to the new look.
- `SetStates(InStates: int32, bAnimate: bool)`: Replaces all active states at once.
- `GetStyle() -> PrismInteractiveStyle`, `HasState(State: EPrismWidgetState(Hovered|Pressed|Focused|Selected|Disabled|Loading|Error)) -> bool`, `SetLook(InLook: PrismInteractiveLook)`, `SetStyle(InStyle: PrismInteractiveStyle)`
