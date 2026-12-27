# PrismTextInput

Parent: Widget (engine)

A text input with a frame drawn by the Prism shape renderer. What it adds to the engine's Editable Text Box: the text can be placed vertically in a frame taller than a line, the hint has a font and colour of its own, caret and selection colours are plain properties, and the frame reacts to hover, focus, error and disabled with the same looks and animation as every other Prism control. A leading icon and a clear button make a search field; Multi Line makes a text area. Editing itself (typing, selection, clipboard, IME, virtual keyboard) is the engine's and behaves as it does there.

## Settings

- `Text: Text`: The text in the input. A view model can bind to it both ways: it changes with every key the user types.
- `HintText: Text`: Shown while the input is empty.
- `Style: PrismTextInputStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismTextInputLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `LeadingIcon: SlateBrush`: An icon before the text, tinted with the look's icon colour. A magnifier here makes a search field.
- `bShowClearButton: bool`: A small cross at the end that empties the input. Shown only while there is text.
- `bMultiLine: bool`: Several lines with wrapping, like a text area. Enter then adds a line instead of committing.
- `bIsPassword: bool {if !bMultiLine}`: Shows dots instead of characters.
- `bIsReadOnly: bool`: The text can be selected and copied but not changed.
- `MaxLength: int32 [0..]`: Longest text accepted, in characters. 0 is no limit.
- `Justification: ETextJustify(Left|Center|Right|InvariantLeft|InvariantRight) = Left`
- `TextVerticalAlignment: EVerticalAlignment(VAlign_Fill|VAlign_Top|VAlign_Center|VAlign_Bottom) = VAlign_Center`: Where the text sits when the input is taller than the text, for example in a Fill slot.
- `Size: PrismSizeConstraints`: Size limits of the frame, so no Size Box is needed around the input.
- `bHasError: bool`: Shows the error look.
- `ErrorMessage: Text {if bHasError}`: Shown under the frame while the input has an error.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Events

- `OnTextChanged(Text: Text)`: The user edited the text: typing, pasting, or the clear button.
- `OnTextCommitted(Text: Text, CommitMethod: ETextCommit(Default|OnEnter|OnUserMovedFocus|OnCleared))`: The user pressed Enter or the input lost focus.

## Functions

- `SetError(bInHasError: bool, InMessage: Text)`: Turns the error look on or off and sets the message under the frame (empty shows the look alone).
- `SetMaxLength(InMaxLength: int32)`: Longest text accepted, in characters. 0 is no limit.
- `SetText(InText: Text)`: Sets the text from code. On Text Changed is for edits by the user and does not fire.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `GetText() -> Text`, `HasError() -> bool`, `SetHintText(InHintText: Text)`, `SetIsPassword(bInIsPassword: bool)`, `SetIsReadOnly(bInIsReadOnly: bool)`, `SetLook(InLook: PrismTextInputLook)`, `SetShowClearButton(bInShow: bool)`, `SetStyle(InStyle: PrismTextInputStyle)`
