# PrismSpinner

Parent: Widget (engine)

A busy indicator for work of unknown length: a turning ring, or three dots lighting up in turn. Call Set Active when the work starts and when it ends. Quick work never shows it (Show Delay), and once it has appeared it stays a moment (Min Show Time), so it neither flashes nor flickers. A stopped spinner draws nothing and costs nothing; it keeps its room unless Keep Space When Stopped is off.

## Settings

- `Style: PrismSpinnerStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismSpinnerLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `bActive: bool`: Whether the work is on. Set it here to show the spinner from the start, and in the designer to preview it.
- `ShowDelay: float = 0.2 [0..]`: Seconds of work before the spinner appears. Work that ends sooner never shows it.
- `MinShowTime: float = 0.5 [0..]`: Seconds the spinner stays once it has appeared, even if the work ends sooner.
- `bKeepSpaceWhenStopped: bool = true`: On: a stopped spinner keeps its size, so nothing around it moves. Off: it takes no room while stopped.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `IsActive() -> bool`: Whether the work is on: the last value given to Set Active.
- `IsShown() -> bool`: Whether the spinner is on screen now. False during the show delay; true for a moment after the work ends.
- `SetActive(bInActive: bool)`: Starts (true) or ends (false) the work. The spinner appears and goes by Show Delay and Min Show Time.
- `SetActiveImmediately(bInActive: bool)`: Shows (true) or stops (false) the spinner at once, without Show Delay or Min Show Time: for an owner that times the work itself, such as a Prism Button that is loading.
- `SetKeepSpaceWhenStopped(bInKeepSpace: bool)`: On: a stopped spinner keeps its size. Off: it takes no room while stopped.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetLook(InLook: PrismSpinnerLook)`, `SetStyle(InStyle: PrismSpinnerStyle)`
