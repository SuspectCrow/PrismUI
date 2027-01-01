# PrismIndicatorButton

Parent: PrismButtonBase (its page has the inherited settings)

An indicator with a label beside it: what a check box, a switch and a radio button have in common. "On" is CommonUI's selected state, so these controls work with input routing, focus, navigation and button groups like any CommonUI button. Clicking the label counts as clicking the control. To design an entry of your own (an icon, a title and a description, a badge), make a Blueprint from one of the subclasses and lay it out freely. Name a Prism Indicator "Indicator" and a Prism Text "Label" and they are driven for you; both are optional.

## Settings

- `PrismStyle: PrismToggleStyle`: The control's design as an asset: the box or track, its mark, the label's look.
- `StyleName: Name {if PrismStyle == nullptr}`: A design the theme has by this name (its Styles list), so another theme can give the control another shape. None, or a name the theme does not have: the theme's default style (CheckBox.Default, Switch.Default or RadioButton.Default), or else the built-in design. In a Blueprint with its own layout the default only reaches an Indicator without a style or a look of its own. The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
- `LabelText: Text`: Text beside the indicator. Empty leaves the indicator alone, with no gap.
- `LabelTypography: Name = Body.Medium`: Text style of the label. A Prism Style brings its own. One changed here stays when the theme's default style is used.

## Widgets a Blueprint of it can have, by name

- `Indicator: PrismIndicator`
- `Label: PrismText`

## Functions

- `SetPrismStyle(InStyle: PrismToggleStyle)`: Uses a style asset for the control's design. Null returns to the Style Name, else the theme's default style, else the built-in design.
- `SetStyleName(InName: Name)`: Uses a style the theme has by this name. None returns to the theme's default style, or else the built-in design.
- `GetLabelText() -> Text`, `SetLabelText(InText: Text)`
