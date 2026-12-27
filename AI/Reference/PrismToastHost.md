# PrismToastHost

Parent: UserWidget (engine)

The place where the player's notifications appear: they stack in a corner of the area this widget has. Put one in a HUD, or in the root layout above every screen, stretched over the area to use. The newest one on screen is used. Without one, notifications appear on the viewport in the top right corner. It only shows them: which ones, and for how long, is the Prism Notification Subsystem's. It takes no clicks and no focus.

## Settings

- `Placement: EPrismToastPlacement(TopLeft|Top|TopRight|BottomLeft|Bottom|BottomRight) = TopRight`: Where in its area the notifications stack.
- `EdgePadding: Margin`: Space between the area's edges and the toasts.
- `EdgePaddingTokens: PrismSideTokens`: A theme number token for each side of Edge Padding. It comes before the number; a side with None keeps its number.
- `Spacing: float = 8 [0..]`: Space between two toasts.
- `MaxToasts: int32 = 3 [1..]`: How many are on screen at once. The rest wait their turn.
- `bNewestAtEdge: bool`: Off: a new one appears after the others, which stay where they are. On: at the edge, and the others make room.
- `ToastClass: Class<PrismToast>`: A Blueprint made from Prism Toast, for a design of your own. Empty uses the ready one.
- `ToastStyle: PrismToastStyle`: The toasts' design. Empty leaves each its own Style or Look.

## Functions

- `SetMaxToasts(InMaxToasts: int32)`: How many are on screen at once. The rest wait their turn.
- `SetNewestAtEdge(bInNewestAtEdge: bool)`: Off: a new one appears after the others, which stay where they are. On: at the edge, and the others make room.
- `SetToastClass(InToastClass: Class<PrismToast>)`: The toasts' class, from the next one that appears. Null uses Prism Toast itself.
- `SetToastStyle(InToastStyle: PrismToastStyle)`: The design of the toasts. Null leaves each its own, from the next one that appears.
- `SetPlacement(InPlacement: EPrismToastPlacement(TopLeft|Top|TopRight|BottomLeft|Bottom|BottomRight))`
