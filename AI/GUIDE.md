# Prism UI for AI agents

Prism UI is a design system for Unreal's UMG and CommonUI: a theme of named values (tokens), one shape renderer, and widgets built on
both. Read this page once. Then open only the pages of what you use:

| Need | Open |
|---|---|
| every setting, function and event of a class or struct | `Reference/<name>.md`, the name without U or F (`PrismButton`); inherited ones are on its parent's page |
| a colour, size, text style or sound to use | `TOKENS.md` |
| a name you do not know | search `INDEX.md`; do not read it whole |

The plugin's own source is rarely needed: the reference has its comments.

## Rules

1. **Tokens, not numbers.** Colours, radii, spacing and text styles are token names (`Primary`, `Radius.Md`, `Spacing.4`, `Body.Medium`).
   A fixed value does not follow the theme. A missing value is a new token in the project's theme, not a number on a widget.
2. **A Prism widget where one exists,** the engine's for pure layout (Overlay, Stack Box, Grid Panel, Spacer). `PrismShape` replaces Border,
   Image backgrounds and Size Box.
3. **The same look twice is a style:** an asset (Content Browser > Add > Prism UI > Style) set on each widget. If the theme should decide it, put
   the asset in the theme's **Styles** and give the widgets its name. For every widget of a kind, add it there under the kind's default name and
   set nothing on the widgets: `CheckBox.Default`, `Switch.Default`, `RadioButton.Default`, `Tooltip.Default`, `Select.Default`, `Section.Default`,
   `Dialog.Default`, `Menu.Default`, `Carousel.Default`, `NumberBox.Default`, `Drag.Default`, and `Button.` + the Variant (`Button.Primary`).
   The order: the widget's style asset, its Style Name or Variant Name, the theme's default, the built-in look. A changed Look keeps out the default.
4. **Change a state, not a copy.** An interactive look has one Normal and small overrides for Hovered, Pressed, Focused, Selected, Disabled.
5. **Never edit the plugin's assets.** A game's theme is a child of `/PrismUI/Themes/UI_PrismThemeDark` in the game's content, set in Project Settings >
   Prism UI > Default Theme.
6. **CommonUI owns screens, focus and Back.** A screen is a Common Activatable Widget in a `PrismScreenStack`. No Set Input Mode, no Add to
   Viewport for screens. Each screen returns its first focus target. Everything works with a gamepad.
7. **No Tick and no per-frame bindings.** Set values when they change; the widgets animate by themselves.

## Which widget

| To show | Use |
|---|---|
| card, panel, background, divider, frame | `PrismShape`; with hover and press looks `PrismStateShape` |
| text; text with bold, colours, icons, links inside | `PrismText`; `PrismRichText` |
| icon that follows the theme | `PrismIcon` |
| button | `PrismButton`: Variant and Control Size; Secondary or Ghost for all but one main action |
| on or off | `PrismSwitch` in settings, `PrismCheckBox` in forms and lists |
| one of a few | `PrismStepper` in a settings row, `PrismRadioGroup` with `PrismRadioButton` when all should be seen |
| one or several of many | `PrismSelect` |
| exact number (how many to buy, field of view) | `PrismNumberBox`: Min Value, Max Value, Step Size, Value Format; On Value Committed when it is done |
| amount | `PrismSlider`; read only `PrismProgressBar` (bar or ring) |
| health, stamina: a value with damage, caps and marks | `PrismLayeredBar` |
| typed text | `PrismTextInput` |
| pages by tabs | `PrismTabBar` with a Widget Switcher |
| long page in parts | `PrismScrollBox` with a `PrismSection` for each part; a `PrismTabBar` can follow it |
| many items | `PrismListView`, `PrismTileView`; the row is a Blueprint of `PrismButton` with the interface User Object List Entry |
| part that opens and closes | `PrismReveal` |
| pages in one place, one at a time (news, a character to choose) | `PrismCarousel`: every child is a page, or Entry Class and Set Items |
| question to the player | node Show Prism Dialog or Show Prism Confirm (`PrismShowDialogAction`, `PrismShowConfirmAction`) |
| short message | node Show Prism Notification (`PrismNotificationLibrary`) |
| help on hover or focus | component `PrismTooltipComponent` on the widget |
| what can be done with an item (right click) | component `PrismMenuComponent` on the widget or the whole list; or the node Show Prism Menu (`PrismShowMenuAction`) |
| carry items between places (bag, chest, weapon slot) | `PrismTileView` with `bAllowDragDrop` on, an item object for every place, also an empty one; On Can Drop (Refuse with a reason), On Item Dropped changes the game's data |
| what the keys do | `PrismActionBar` for the screen, `PrismKeyHint` for one key |
| choosing a key | `PrismKeySelector` |
| waiting | a button's Set Is Loading; `PrismSpinner`; `PrismSkeleton` in place of content |
| something new | `PrismBadge` |

A settings menu is not built by hand when the project has the Prism Settings plugins: its rows are data.

## Building in the editor

With Unreal's MCP server: `UMGToolSet` makes the Blueprint and adds widgets, `ObjectTools.set_properties` sets them, then
`CompileWidgetBlueprint`, then save. Property names are the reference's, structs are nested JSON:

```json
PrismShape:  {"Appearance": {"Fills": [{"Type": "Solid", "Color": {"Token": "Surface"}}], "CornerRadius": {"Token": "Radius.Lg"}, "ShadowPreset": "Shadow.Md"},
              "ContentPaddingTokens": {"Left": "Spacing.6", "Top": "Spacing.6", "Right": "Spacing.6", "Bottom": "Spacing.6"}}
PrismText:   {"Text": "Paused", "Typography": "Heading.Large", "ColorMode": "Custom", "TextColor": {"Token": "Text.Primary"}}
PrismButton: {"LabelText": "Resume", "Variant": "Primary", "ControlSize": "Large"}
```

- `set_properties` answers false when one name is wrong, but sets the others: read the values back.
- Unknown keys inside a struct and unknown token names give no error there. Token names are checked when the asset is saved: read the log.
- In Python `set_editor_property("LabelText", ...)` takes the same names. In C++ call the setters on the page.
- Python adds a component with `unreal.PrismWidgetScripting.add_component_to_widget(blueprint, unreal.PrismMenuComponent, "Bag")`, which returns it. Compile after it.
- A new Blueprint of a Prism widget starts with its ready layout. Its parts are found by name (each page lists them): keep those names.
- Space between widgets is the slot's Padding; space inside a shape is its Content Padding.

## Easy to get wrong

- `Fills` and `Strokes` are stored bottom to top, `Shadows` top first.
- A state's value counts only with its box ticked: `bOverrideFills` with `Fills`, `bSetContentColor` with `ContentColor`.
- `TextColor` counts only with Color Mode Custom. Text in a button or other control: Color Mode Inherit, so it follows the state.
- A style asset replaces the widget's own look completely: do not set both.
- Colours in `Value` are linear. For a Figma hex use the token, or `ColorFromHex` of `PrismThemeLibrary`.
- The built-in theme has no icons: names come from the project's theme (its Icons map).
- Background Blur costs a pass for each shape: a few panels, never list rows.
- Reduced motion and text size are the player's (`PrismThemeLibrary`): leave room for text 1.5 times as large.

## Text

- A text is written on the widget that shows it, or in a String Table when several do or code picks it; not in C++.
- Whole sentences with named places (`{Player} found {Item}`), never joined pieces. Leave 40 % more room than the English.
- A placeholder that code replaces has Localize off, so nobody translates it.

## Before you say it is done

Compile the Blueprint, save it and read the log for Prism's token warnings. Look at the screen in Play at two sizes. Reach everything with
the arrow keys only. `Prism.Debug 1` in the console shows focus, input and theme.

After a change to Prism's own classes or comments: `UnrealEditor-Cmd.exe <project> -run=PrismAgentReference` writes the reference again.
