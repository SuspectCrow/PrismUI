# PrismThemeSubsystem

Parent: GameInstanceSubsystem (engine)

Holds the themes of one running game: the active theme and, optionally, a theme per local player. One instance per game instance, so two play-in-editor sessions do not share a theme and nothing survives the end of a session.

## Events

- `OnThemeChanged(NewTheme: PrismTheme, Player: LocalPlayer)`: Fired after a theme switch. Player is null when the game's theme changed.

## Functions

- `GetActiveTheme() -> PrismTheme`: The theme of the game. Never null.
- `GetPlayerTheme(Player: LocalPlayer) -> PrismTheme`: The theme a local player's widgets use: their own if one is set, otherwise the game's. Never null.
- `SetActiveTheme(NewTheme: PrismTheme)`: Switches the theme of the whole game. Every Prism widget updates. Null returns to the project default.
- `SetPlayerTheme(Player: LocalPlayer, NewTheme: PrismTheme)`: Gives one local player a theme of their own (split-screen). Null removes it, so the player follows the game.
