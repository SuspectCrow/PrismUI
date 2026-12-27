# PrismButtonBase

Parent: CommonButtonBase (engine)

What every clickable Prism control shares: it is a CommonUI button (input routing, focus, navigation, input actions, selection, button groups, sounds), it works without a Blueprint by building its own widget tree, it turns CommonUI's hover, press, focus, selection and enabled state into one set of Prism states, and it follows the theme. With CommonUI's Requires Hold it is clicked by holding it, for the theme's Duration.Hold (one second), or for the times of a Hold Data class when one is set on the control or in the project's CommonUI input data. That time holds for its input action too, whatever the action's own Hold trigger says: a control fills at one speed. Subclasses say what the control is made of (BuildDefaultWidgetTree), how it is styled (RefreshStyle) and what shows its states (ApplyStates). Prism Button, Check Box, Switch and Radio Button are all this class underneath.

## Settings

- `bBlockClicksWhileLoading: bool = true`: Whether clicks are ignored while loading, so the work is not started twice.
- `LoadingShowDelay: float = 0.2 [0..]`: Seconds of loading before it shows. Work that ends sooner never shows it, so quick work does not flash.
- `LoadingMinShowTime: float = 0.5 [0..]`: Seconds loading stays shown once it has appeared, even if the work ends sooner, so it does not flicker.
- `Sounds: PrismButtonSounds`: What the control plays, as sound tokens of the theme. A sound asset set with CommonUI (a Sound Override above, or one in the Style class) plays instead of the token for the same event.
- `ThemeOverride: PrismTheme`: A theme for this control and everything inside it. Empty follows the surrounding theme.
- `PreviewStates: int32`: States to show in the designer, to check hover, press and the rest without running the game. Not used at runtime.

## Functions

- `IsLoading() -> bool`: Whether the work is on: the last value given to Set Is Loading.
- `IsLoadingShown() -> bool`: Whether the Loading look shows now: false during the delay, true for a moment after the work ends.
- `SetIsLoading(bInLoading: bool)`: Starts (true) or ends (false) the work the control waits for. The Loading look (and a Prism Button's spinner or fill) appears after Loading Show Delay and stays at least Loading Min Show Time. While loading, clicks and the gamepad's accept are ignored unless Block Clicks While Loading is off; focus stays on the control.
- `SetLooksSelected(bInLooksSelected: bool)`: Shows the look's Selected state without selecting the control: a tab bar does this for the tab around the selected sub-tab. A control that is selected shows it either way.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this control and everything inside it. Null follows the surrounding theme again.
- `LooksSelected() -> bool`
