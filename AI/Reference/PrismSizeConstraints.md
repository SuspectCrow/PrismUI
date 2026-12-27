# PrismSizeConstraints

Size limits built into Prism widgets, so a Size Box wrapper is not needed for them. They shape the size the widget asks for; like a Size Box, a Fill slot can still give it more room.

## Settings

- `bOverrideWidth: bool`
- `Width: float [0..] {if bOverrideWidth}`: Fixed width, ignoring the content's width.
- `bOverrideHeight: bool`
- `Height: float [0..] {if bOverrideHeight}`: Fixed height, ignoring the content's height.
- `bOverrideMinWidth: bool`
- `MinWidth: float [0..] {if bOverrideMinWidth}`
- `bOverrideMinHeight: bool`
- `MinHeight: float [0..] {if bOverrideMinHeight}`
- `bOverrideMaxWidth: bool`
- `MaxWidth: float [0..] {if bOverrideMaxWidth}`
- `bOverrideMaxHeight: bool`
- `MaxHeight: float [0..] {if bOverrideMaxHeight}`
- `bOverrideAspectRatio: bool`
- `AspectRatio: float = 1 [0.01..] {if bOverrideAspectRatio}`: Width divided by height (1.78 for 16:9). The side that is not fixed follows the other one.
