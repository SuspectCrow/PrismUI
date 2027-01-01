![Prism UI: one theme, every look. Free UI library for Unreal Engine.](Resources/Readme/Banner.png)

# Prism UI

A UI design system for Unreal Engine projects that use CommonUI: a theme of named values (tokens), one renderer for shapes,
strokes and shadows, and a widget library built on both. It works beside UMG and CommonUI and replaces neither.

**Status:** beta (0.1.0), in development. Made with Unreal Engine 5.8 on Windows (DX12); other versions and platforms are not tested.

One screen, two themes. Only the theme is different:

| Dark | Light |
| --- | --- |
| ![A bag screen in the dark theme: item tiles, an item card, two bars and key hints](Tests/Pictures/Sample_Dark.png) | ![The same bag screen in the light theme](Tests/Pictures/Sample_Light.png) |

## What is in it

- **Themes:** colours, typography, spacing, radii, shadows, easing, icons, sounds and widget styles by name, with aliases and
  parent themes. Dark and light themes are included, each with a colour-blind version.
- **Shapes:** round, cut or smooth corners, several fills (solid, gradient, image, material), strokes and shadows.
- **Text:** theme text styles, gradients, several shadows, rich text with icons and links.
- **Widgets:** button, check box, switch, radio group, tab bar, slider, stepper, number box, select, text input, progress bar and ring,
  layered bar, list and tile view (with drag and drop), carousel, scroll box, sections, dialog, notifications, tooltip, context menu, badge, spinner, skeleton, key hint,
  action bar, key selector and more.
- **Input:** made for mouse, keyboard and gamepad, through CommonUI.
- **Accessibility:** reduced motion, text size and colour-blind themes.
- **Languages:** the plugin's own words (Yes, No, key names) are in English and Turkish.
- **Editor:** a token picker, a token editor, gradient and fill windows, and checks for wrong token names on save.

<details>
<summary><b>Pictures of the widgets</b></summary>

| | |
| --- | --- |
| Buttons<br>![Buttons](Tests/Pictures/Buttons_Dark.png) | Inputs<br>![Inputs](Tests/Pictures/Inputs_Dark.png) |
| Lists<br>![Lists](Tests/Pictures/Lists_Dark.png) | Overlays<br>![Overlays](Tests/Pictures/Overlays_Dark.png) |
| Status and keys<br>![Status and keys](Tests/Pictures/Status_Dark.png) | Shapes<br>![Shapes](Tests/Pictures/Shapes_Dark.png) |

Drawn by the plugin's own tests, in Unreal Engine 5.8.

</details>

## Install

You need a C++ project, because the plugin is built from source.

1. Close the editor and clone this repository into your project's `Plugins` folder:

   ```
   git clone https://github.com/SuspectCrow/PrismUI.git Plugins/PrismUI
   ```

2. Enable **Prism UI** in the project's `.uproject` file, in `Plugins`. This enables CommonUI and Enhanced Input too:

   ```json
   { "Name": "PrismUI", "Enabled": true }
   ```

3. CommonUI needs its own viewport client. In `Config/DefaultEngine.ini`:

   ```ini
   [/Script/Engine.Engine]
   GameViewportClientClassName=/Script/CommonUI.CommonGameViewportClient

   [ConsoleVariables]
   ; Only for actions that are held: they fill their key hint, and a quick tap does not run them.
   CommonUI.bEnhancedInputDynamicallyResolveHoldKeysForInputAction=1
   CommonUI.AlwaysWaitForHoldActionToComplete=1
   ```

   In `Config/DefaultGame.ini`, for Enhanced Input actions in CommonUI, and so Enter clicks the focused button:

   ```ini
   [/Script/CommonInput.CommonInputSettings]
   bEnableEnhancedInputSupport=True

   [/Script/CommonUI.CommonUISettings]
   CommonButtonAcceptKeyHandling=TriggerClick
   ```

4. Generate the project files, build, and open the editor. The widgets are in the UMG palette under **Prism UI**, and new
   assets are in the Content Browser under **Add > Prism UI**.

## Start

1. Make a theme (**Add > Prism UI**) in your game's content and give it `/PrismUI/Themes/UI_PrismThemeDark` or
   `UI_PrismThemeLight` as its parent. Do not edit the plugin's own assets.
2. Choose it in **Project Settings > Plugins > Prism UI > Default Theme**. Without one, the built-in dark theme is used.
3. Use token names (`Primary`, `Radius.Md`, `Body.Medium`) on widgets instead of fixed values, so they follow the theme.

The plugin has no input actions of its own. For Accept and Back keys, make an Input Mapping Context and set it as
**UI Mapping Context** in the same settings page. Key icons come from a **Prism Key Glyphs** asset; without one, key names are shown.

## See it all

Open `/PrismUI/Showcase/L_PrismShowcase` and press **Play**: the widgets on one screen, with the theme, the text size and reduced motion to
change on top. Nine pages: foundations, shapes, text and icons, buttons, inputs, lists, status and keys, overlays, and a small game screen made
of them. It is not part of a Shipping build.

## Documentation

- [`AI/GUIDE.md`](AI/GUIDE.md): which widget to use, the rules and common mistakes. Written for AI agents, useful for people.
- [`AI/INDEX.md`](AI/INDEX.md): every class and struct in one line.
- [`AI/Reference/`](AI/Reference): settings, functions and events of each one.
- [`AI/TOKENS.md`](AI/TOKENS.md): the tokens of the built-in theme.

## Languages

The plugin's own words are translated in `Content/Localization/PrismUI`, a localization target the engine loads and packages by
itself. Two things are the project's part: the language has to be in **Project Settings > Packaging > Languages to Package**, and
**Internationalization Support** there has to cover it. When your project has its own translation of one of these words, with the same
namespace and key, that one is shown.

## Development

The automation tests are named `PrismUI.*`. Those that draw need a renderer (`-RenderOffScreen`, not `-nullrhi`): among them the picture tests,
which compare the showcase with `Tests/Pictures`. After a change made on purpose, run them with `-PrismAcceptPictures` and commit the new
pictures. `Tools/Python` has the scripts that make the plugin's own materials, textures,
sounds, themes and showcase; run them with the editor's Python (`UnrealEditor-Cmd.exe <project> -run=pythonscript -script=<file>`).
Comments that name `Tools/Scripts` mean helper scripts of the project the plugin is developed in; they are not here.

## License

[MIT](LICENSE). You can use, change, publish and sell work made with it, as long as the copyright and licence text stays with
copies of the code. Parts made by others are listed in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
