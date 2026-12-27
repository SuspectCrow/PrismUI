# PrismKeySelector

Parent: PrismButtonBase (its page has the inherited settings)

Picks a key by pressing it, for a key binding row. Click it, or press accept on it, and it waits for a key: keyboard, mouse button, mouse wheel or gamepad, wherever the cursor is, and with Ctrl, Shift and Alt combos when allowed. While it waits, every press goes to it and nothing else on screen reacts. It only reports the key (On Key Selected) and shows it. Storing it in the player's input settings, conflicts and resetting to the default belong to whoever owns the row: when they refuse a key, they put the old one back with Set Selected Key. Use it as it is, or make a Blueprint from it: a Prism State Shape "Background", a Prism Shape "Chip", a Prism Shape "TimeoutFill", a Prism Text "KeyText" and a Prism Icon "KeyIcon" are driven by the look; each is optional.

## Settings

- `SelectedKey: InputChord`: The key shown now. Set Selected Key changes it without reporting; pressing a key changes it and reports. A view model can bind to it both ways.
- `AcceptedKeys: EPrismAcceptedKeys(KeyboardAndMouse|Gamepad|Any) = Any`: Which keys count. A settings screen often has one column for keyboard and mouse and one for gamepad.
- `bAllowCombos: bool = true`: Ctrl, Shift and Alt held while a keyboard or mouse key goes down make a combo ("Ctrl + H"); one pressed and released on its own is chosen by itself. Off: a modifier is chosen the moment it goes down. Gamepad buttons never take modifiers.
- `BlockedKeys: Array<Key>`: Keys that can never be chosen, such as the keys that open the menu. They still count as modifiers of a combo.
- `CancelKeys: Array<Key>`: Keys that stop waiting without a choice; they can never be chosen. The gamepad's View button, not B, so B can be bound like any other button.
- `TimeoutSeconds: float = 10 [0..]`: Seconds to press a key before waiting ends by itself. 0 waits until a key or a cancel key.
- `ListeningText: Text = "Press a key"`: On the chip while waiting for a key.
- `EmptyText: Text = "Unbound"`: On the chip when there is no key.
- `PrismStyle: PrismKeySelectorStyle`: The selector's design as an asset. When set, it replaces the Look below.
- `Look: PrismKeySelectorLook {if PrismStyle == nullptr}`

## Widgets a Blueprint of it can have, by name

- `Background: PrismStateShape`
- `Chip: PrismShape`
- `TimeoutFill: PrismShape`
- `KeyText: PrismText`
- `KeyIcon: PrismIcon`: Shows a single key's icon in place of its text, for keys that have one. Without this widget the text shows.
- `Modifiers: HorizontalBox`: Holds the chips of a combo's Ctrl, Shift and Alt (Chip Per Key). Without this widget a combo stays on one chip.

## Events

- `OnKeySelected(SelectedKey: InputChord)`: A key was pressed and is now shown. Not called by Set Selected Key.
- `OnListeningChanged(bIsListening: bool)`: The selector started or stopped waiting for a key.
- `OnCancelled()`: Waiting ended without a key: a cancel key, the time ran out, or another selector started.

## Functions

- `CancelListening()`: Stops waiting without a key, and says so through On Cancelled.
- `GetEffectiveLook() -> PrismKeySelectorLook`: The look in use: the style asset's, or the widget's own.
- `GetKeyText() -> Text`: The text on the chip now; with Chip Per Key, the whole combo in one text.
- `SetPrismStyle(InStyle: PrismKeySelectorStyle)`: Uses a style asset for the selector's design. Null returns to the Look below.
- `SetSelectedKey(InSelectedKey: InputChord)`: Shows a key without reporting it: the row's current binding, or the old key back after a refused one.
- `StartListening()`: Waits for a key. Another selector that was waiting stops, as if cancelled. Does nothing while disabled.
- `GetSelectedKey() -> InputChord`, `IsListening() -> bool`, `SetAcceptedKeys(InAcceptedKeys: EPrismAcceptedKeys(KeyboardAndMouse|Gamepad|Any))`, `SetAllowCombos(bInAllowCombos: bool)`, `SetBlockedKeys(InBlockedKeys: Array<Key>)`, `SetLook(InLook: PrismKeySelectorLook)`
