# PrismSelectOption

Parent: Object (engine)

A ready-made item for a Prism Select: a label, a value to tell options apart, and room for anything else. A select takes any object as an item; this one is for when a label is all that is needed.

## Settings

- `Label: Text`
- `Value: Name`: An identifier for code: the option's meaning, independent of the label's language.
- `Tooltip: PrismTooltipContent`: Shown beside the option's row while it is highlighted. Empty shows none.
- `Payload: Object`: Whatever the option stands for: a data asset, a save slot, a player state.
