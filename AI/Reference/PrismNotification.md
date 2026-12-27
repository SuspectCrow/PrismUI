# PrismNotification

Something to tell the player in a corner of the screen, without stopping them.

## Settings

- `Id: Name`: A name for it. Showing another one with the same Id changes this one in place ("Downloading 40%") instead of adding a second, and it can be removed by it. Empty gets an Id of its own.
- `Title: Text`: Empty hides it.
- `Body: Text`: The message, in rich text: theme tags work. Empty hides it.
- `Kind: EPrismNotificationKind(Info|Success|Warning|Error) = Info`: Its colour, sound and icon, as the toast's look sets them for each kind.
- `Icon: Name`: An icon of the theme for this one. None uses the kind's.
- `Duration: float [0..] {if !bUntilRemoved}`: Seconds on screen, in real time. 0 uses the theme's Duration.Notification.
- `bUntilRemoved: bool`: It stays until it is removed, or until one with the same Id takes its place.
- `Priority: int32`: Higher ones are shown first. When every place is taken, a higher one takes the place of the lowest, which comes back when there is room again. Equal ones wait their turn.
