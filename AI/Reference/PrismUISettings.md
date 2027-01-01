# PrismUISettings

Parent: DeveloperSettings (engine)

Project-wide Prism UI settings (Project Settings > Plugins > Prism UI).

## Settings

- `DefaultTheme: Soft<PrismTheme>`: Theme used at start-up and in the designer. Empty uses the built-in dark theme.
- `AvailableThemes: Array<Soft<PrismTheme>>`: Themes the game offers (for a settings screen, for example). Purely informational to the plugin.
- `DesignResolution: IntPoint [1..]`: The frame size the UI is designed at in Figma. The DPI curve of the project should give a scale of 1.0 at this size; the Prism debug overlay reports the difference.
- `bPixelSnappingByDefault: bool = true`: Default for new shapes: round positions to whole device pixels so thin strokes stay crisp.
- `TextShadowResolution: float = 0.5 [0.05..1]`: How finely Prism Text draws the textures of its soft shadows (blur, spread, inner and long shadows), as a share of the screen's pixels: 1 is full resolution, 0.5 half (about a quarter of the memory and drawing time), 0.05 a twentieth. Only those textures change: the letters, and the lines they sit on, stay as they are. A shadow is never drawn coarser than its blur hides (1.5 pixels of its deviation), so hard and slightly blurred shadows stay sharp and only wide blurs go as low as the setting. The console variable Prism.TextShadow.Resolution overrides it at run time, for a graphics quality option.
- `DialogZOrder: int32 = 1000`: The viewport layer of a Prism Dialog opened without a stack: above the game's screens and below Prism tooltips (10000 by default), so a tooltip inside a dialog still shows. Each dialog open at the same time goes one above the last.
- `MenuZOrder: int32 = 9000`: The viewport layer of an open Prism Menu: above dialogs and notifications, and below Prism tooltips (10000 by default), which say why one of its rows cannot be chosen. Each submenu goes one above its menu.
- `MenuAction: Soft<InputAction>`: The Input Action that opens the menu of the focused widget (Prism Menu component). Its keys come from the player's mapping contexts, such as the UI Mapping Context. Empty: the gamepad's top face button opens it. The keyboard's Menu key and Shift+F10 always do.
- `MoveAction: Soft<InputAction>`: The Input Action that picks up the focused item of a Prism Tile View with Allow Drag Drop on, to carry it with keys or a gamepad. Its keys come from the player's mapping contexts, such as the UI Mapping Context. Empty: M and the gamepad's left face button do.
- `NotificationZOrder: int32 = 5000`: The viewport layer of notifications when no Prism Toast Host is on screen: above dialogs and below Prism tooltips by default. A host placed in a widget is drawn where that widget is.
- `UIMappingContext: Soft<InputMappingContext>`: Input mappings the UI needs everywhere (accept, back), added for every local player as soon as it has a player controller and kept for as long as it exists. CommonUI and the Prism Key Hint find an Input Action's keys only in mapping contexts the player has. Empty adds nothing. A game that clears all mappings itself adds it again.
- `UIMappingContextPriority: int32`: The priority of the UI mappings among the player's mapping contexts: higher wins a key that two contexts map.
- `KeyGlyphs: Soft<PrismKeyGlyphs>`: What keys are called on Prism Key Hints and action bars. Empty uses the built-in names (Prism Key Glyphs).
