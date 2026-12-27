# PrismNotificationSubsystem

Parent: LocalPlayerSubsystem (engine)

The notifications of one local player: which are shown, for how long, and where. They appear in the newest Prism Toast Host on screen. Without one, a host is put on the viewport for as long as there is something to show. They outlive a level change: with no place to appear, time stands still for them. From a Blueprint, use the Show Prism Notification node.

## Functions

- `HasNotification(Id: Name) -> bool`: Whether one with this Id is shown or waiting.
- `Remove(Id: Name) -> bool`: Takes one away, shown or waiting. Returns false when there is none with that Id.
- `Show(Notification: PrismNotification) -> Name`: Shows a notification from the next frame on, or changes the one with the same Id. Returns its Id.
- `RemoveAll()`
