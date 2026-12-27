# PrismNotificationLibrary

Parent: BlueprintFunctionLibrary (engine)

Notifications from a Blueprint graph (see Prism Notification Subsystem).

## Functions

- `RemoveAllPrismNotifications(WorldContextObject: Object, OwningPlayer: PlayerController)`: Takes every notification of a player away, shown and waiting.
- `RemovePrismNotification(WorldContextObject: Object, Id: Name, OwningPlayer: PlayerController) -> bool`: Takes a notification away, shown or waiting. Returns false when there is none with that Id.
- `ShowPrismNotification(WorldContextObject: Object, Title: Text, Body: Text, Kind: EPrismNotificationKind(Info|Success|Warning|Error), Id: Name, Icon: Name, Duration: float, bUntilRemoved: bool, Priority: int32, OwningPlayer: PlayerController) -> Name node "Show Prism Notification"`: Tells the player something in a corner of the screen, without stopping them or taking input. It appears in the Prism Toast Host on screen, or in the top right corner of the viewport when there is none. @param Title The heading. Empty hides it. @param Body The message, in rich text: theme tags work. Empty hides it. @param Kind Its colour, sound and icon. @param Id A name for it. Showing another one with the same Id changes this one in place ("Downloading 40%") and starts its time again. @param Icon An icon of the theme for this one. None uses the kind's. @param Duration Seconds on screen, in real time. 0 uses the theme's Duration.Notification. @param bUntilRemoved It stays until Remove Prism Notification, or until one with the same Id takes its place. @param Priority Higher ones are shown first, and take the place of lower ones when there is no room. @param OwningPlayer Whose notification it is. Empty uses the first local player. @return Its Id: the one given, or one made for it.
