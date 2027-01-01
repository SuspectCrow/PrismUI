# PrismItemDrag

Parent: DragDropOperation (engine)

An item on its way from one Prism Tile View to another place, in the same view or in another one: what it is, where it comes from and the place it is over. The same object for the mouse, the keys and a gamepad. The views' events hand it to the game, which answers with Refuse; Prism itself never moves an item between lists. A Blueprint of this class, set as the view's Drag Drop Operation Class, can carry values of its own.

## Functions

- `GetItem() -> Object`: The item that is carried.
- `GetReason() -> Text`: Why the place was refused.
- `GetSourceView() -> PrismTileView`: The view it was picked up in.
- `GetTargetItem() -> Object`: The item of the place it is over, which may be an empty place of the game. None while it is over no place.
- `GetTargetView() -> PrismTileView`: The view of the place it is over.
- `IsRefused() -> bool`: Whether the game said no to the place the item is over.
- `Refuse(Reason: Text)`: Says no: in On Can Pick Up the item stays where it is, in On Can Drop it cannot be put there. @param Reason Shown beside the place the item cannot be put in. Empty shows only the refused look.
