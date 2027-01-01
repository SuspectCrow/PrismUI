# PrismDialog

Parent: CommonActivatableWidget (engine)

A dialog: a title, a body in rich text (theme tags work) and a row of buttons over a darkened screen. A CommonUI screen: while it is open, input goes to it alone, focus cannot leave it and the screen behind takes no clicks. Choosing a button reports its Id (On Result) and closes the dialog. Open one with the Show Prism Dialog node, on the viewport or on a CommonUI stack. As it is, it builds a ready layout. For a design of your own make a Blueprint from it: name a Prism Text "TitleText", a Prism Rich Text "BodyText" and a panel (a Wrap, Horizontal or Vertical Box) "ButtonPanel" to have them filled in; each is optional. Name the widget that frames them "Panel" and it grows into place as the dialog opens. As on a Prism Button, the look (Style or Look) drives the parts it knows by name: a Prism Shape "Backdrop", a Prism Shape "Panel", the texts' typography and, in a Vertical Box, the spacing; rename a part to design it by hand. A new Blueprint starts with the ready layout.

## Settings

- `Style: PrismDialogStyle`: The dialog's design as an asset. When set, it replaces the Look below.
- `StyleName: Name {if Style == nullptr}`: A style the theme has by this name (its Styles list), so another theme can give the dialog another design. None, or a name the theme does not have: the theme's Dialog.Default while the Look below is unchanged, or else the Look. Not used while a Style is set.
- `Look: PrismDialogLook {if Style == nullptr}`

## Widgets a Blueprint of it can have, by name

- `Panel: Widget`: The widget that frames the content; the motion scales it, and the look styles it when it is a Prism Shape.
- `Backdrop: PrismShape`: The screen-filling shape behind the panel: it darkens the screen and takes the clicks meant for it.
- `TitleText: PrismText`
- `BodyText: PrismRichText`
- `ButtonPanel: PanelWidget`

## Events

- `OnResult(ButtonId: Name)`: Reports the chosen button's Id, just before the dialog closes.

## Functions

- `Choose(ButtonId: Name)`: Chooses a button as a click would: reports it and closes the dialog. Only the dialog's own buttons count, once.
- `GetButton(ButtonId: Name) -> PrismButton`: The button made for an Id, or null.
- `GetCancelButtonId() -> Name`: The Id Back chooses, or None when no button is marked Cancel.
- `GetEffectiveLook() -> PrismDialogLook`: The look in use: the style asset's, or the widget's own.
- `GetFocusedButtonId() -> Name`: The Id focus starts on, or None without buttons.
- `IsClosing() -> bool`: True from the moment a dialog on the viewport closes until its fade out ends and it is removed.
- `IsResultChosen() -> bool`: True once a button was chosen: the dialog is closing or closed.
- `SetContent(InTitle: Text, InBody: Text, InButtons: Array<PrismDialogButton>)`: Sets what the dialog says and offers. The buttons are made anew.
- `SetStyle(InStyle: PrismDialogStyle)`: Uses a style asset for the dialog's design. Null returns to the Style Name, else the theme's default style, else the Look below.
- `SetStyleName(InName: Name)`: Uses a style the theme has by this name. None returns to the Look.
- `GetBody() -> Text`, `GetButtons() -> Array<PrismDialogButton>`, `GetTitle() -> Text`, `SetLook(InLook: PrismDialogLook)`
