# PrismButton

Parent: PrismButtonBase (its page has the inherited settings)

A button drawn by Prism and driven by CommonUI. Everything CommonUI gives a button still applies: input routing, focus and navigation with keyboard and gamepad, triggering input actions, hold-to-confirm, selection and button groups, click sounds. Prism adds the look: a background with fills, strokes and shadows per state, animated between states, taken from the theme. Use it as it is (drop it in the designer, pick a Variant and a Size, type a label), or make a Blueprint from it and lay out your own content. In a Blueprint, name a Prism State Shape "Background" and a Prism Text "Label" and the button drives them; both are optional. A Prism Icon named "LeadingIcon" and one named "TrailingIcon" show the button's icons. For loading, a Prism Spinner named "Spinner" and a Prism Loading Fill named "LoadingFill" are driven too. With Requires Hold the button is clicked by holding it. The same fill shows how much of the hold is done and goes back when it is let go early.

## Settings

- `LabelText: Text = "Button"`
- `LeadingIconName: Name`: An icon of the theme (its Icons list) before the label, in the label's colour in every state. For a button with only an icon, clear the Label Text. The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
- `TrailingIconName: Name`: An icon of the theme after the label. The names come from the same theme as Leading Icon Name's.
- `PrismStyle: PrismButtonStyle`: The button's design as an asset. When set, it replaces the Variant below, and the Size unless its Set Size is off.
- `VariantName: Name {if PrismStyle == nullptr}`: A look the theme has by this name (its Styles list), so another theme can give the button another shape. None, or a name the theme does not have: the style the theme has for the Variant below (Button.Primary, Button.Ghost...), or else the Variant's built-in look. The names offered here, and what the designer draws, come from Project Settings > Prism UI > Default Theme.
- `Variant: EPrismButtonVariant(Primary|Secondary|Outline|Ghost|Danger|Tab) = Primary {if PrismStyle == nullptr}`: A ready-made look, built from the theme's colours.
- `ControlSize: EPrismControlSize(Small|Medium|Large) = Medium`: Height, padding, label size and icon size (the theme's Control.Height.* and Icon.* tokens). A style can set them itself.
- `ContentAlignment: EPrismContentAlignment(Left|Center|Right) = Center`: Where the icons and the label stand when the button is wider than they are: left for the entries of a vertical menu. A style can set it itself. A Blueprint of the button lays its content out itself.
- `BusyMode: EPrismButtonBusyMode(Replace|Beside|Fill|LookOnly) = Replace`: What shows while loading, besides the look's Loading state.
- `LoadingSpinnerStyle: PrismSpinnerStyle`: The loading spinner's design. Empty: a ring in the label's colour for Replace, small dots for Beside. A Blueprint button's own Spinner keeps the look set on it unless this is set.
- `LoadingProgress: float [0..1] {if BusyMode == EPrismButtonBusyMode::Fill}`: How much of the work is done, 0..1, for Busy Mode Fill.

## Widgets a Blueprint of it can have, by name

- `Background: PrismStateShape`: The shape drawn behind the content. Created by the button itself when it has no Blueprint.
- `Label: PrismText`
- `LeadingIcon: PrismIcon`: Shows Leading Icon Name, and nothing while there is none. Created by the button when it has no Blueprint.
- `TrailingIcon: PrismIcon`: Shows Trailing Icon Name, and nothing while there is none. Created by the button when it has no Blueprint.
- `Spinner: PrismSpinner`: Turns while loading, in Replace and Beside. Created by the button when it has no Blueprint.
- `LoadingFill: PrismLoadingFill`: Fills while loading, in Fill, and while the button is held. Created by the button when it has no Blueprint.

## Functions

- `SetContentAlignment(InAlignment: EPrismContentAlignment(Left|Center|Right))`: Where the icons and the label stand when the button is wider than they are. A style can set it itself.
- `SetLeadingIconName(InIcon: Name)`: Shows an icon of the theme before the label. None shows none.
- `SetLoadingProgress(InProgress: float)`: How much of the work is done, 0..1: the fill of Busy Mode Fill.
- `SetPrismStyle(InStyle: PrismButtonStyle)`: Uses a style asset for the button's design. Null returns to the Variant Name, or else the theme's style for the Variant.
- `SetTrailingIconName(InIcon: Name)`: Shows an icon of the theme after the label. None shows none.
- `SetVariantName(InName: Name)`: Uses a style the theme has by this name. None returns to the theme's style for the Variant, or else the Variant's built-in look.
- `GetLabelText() -> Text`, `GetLeadingIconName() -> Name`, `GetLoadingProgress() -> float`, `GetTrailingIconName() -> Name`, `SetBusyMode(InMode: EPrismButtonBusyMode(Replace|Beside|Fill|LookOnly))`, `SetControlSize(InSize: EPrismControlSize(Small|Medium|Large))`, `SetLabelText(InText: Text)`, `SetVariant(InVariant: EPrismButtonVariant(Primary|Secondary|Outline|Ghost|Danger|Tab))`
