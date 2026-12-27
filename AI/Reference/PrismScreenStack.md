# PrismScreenStack

Parent: CommonActivatableWidgetStack (engine)

CommonUI's widget stack with a transition that comes from the theme. It behaves as Common Activatable Widget Stack does: Push Widget shows a screen, a screen that deactivates leaves, and Transition Type says how they change (a fade, a slide or a zoom). How long that takes and its easing are theme tokens, and with reduced motion screens change at once.

## Settings

- `Transition: PrismTransition`: Time and easing of a change of screens. Half of the time the old screen leaves, half of it the new one comes.

## Functions

- `SetTransition(InTransition: PrismTransition)`: Changes the transition's time and easing. Set Transition Duration is CommonUI's and lasts until the theme changes.
