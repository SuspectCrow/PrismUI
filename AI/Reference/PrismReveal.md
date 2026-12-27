# PrismReveal

Parent: ContentWidget (engine)

Opens and closes its content: it grows to the content's height or shrinks to nothing, and what is below it moves along. The content is cut at the edge on the way, not squeezed; closed, it takes no clicks and no focus. A Prism Section that can be closed has one around its content, named "ContentReveal". Use it by itself for any other part that opens, with Set Open.

## Settings

- `bOpen: bool = true`: Whether it is open. In the designer a closed one opens while something inside it is selected.
- `ContentPadding: Margin`: Space around the content. It opens and closes with it.
- `ContentPaddingTokens: PrismSideTokens`: A theme number token for each side of Content Padding. It comes before the number; a side with None keeps its number.
- `Transition: PrismTransition`: How it opens and closes. 0 seconds jumps.

## Functions

- `IsOpen() -> bool`: Whether it is open or on its way there.
- `IsOpeningOrClosing() -> bool`: Whether it is moving now.
- `SetContentPadding(InPadding: Margin)`: Space around the content, on every side: the sides' tokens are let go. It opens and closes with the content.
- `SetContentPaddingTokens(InTokens: PrismSideTokens)`: A theme number for each side of the content padding. A side with None keeps its number.
- `SetOpen(bInOpen: bool, bAnimate: bool)`: Opens or closes it. It jumps without Animate, and while it has not been on screen yet.
- `SetTransition(InTransition: PrismTransition)`: How it moves, from the next time it opens or closes.
