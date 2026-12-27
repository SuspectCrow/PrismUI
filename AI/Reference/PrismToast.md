# PrismToast

Parent: UserWidget (engine)

One notification on the screen: a strip in its kind's colour, an icon, a title, a body in rich text (theme tags work) and a bar that runs out with its time. It takes no clicks and no focus. A Prism Toast Host makes these; the Show Prism Notification node fills them. As it is, it builds a ready layout. For a design of your own make a Blueprint from it and set it as the host's Toast Class. Name a Prism Text "TitleText", a Prism Rich Text "BodyText", a Prism Icon "Icon", a Prism Progress Bar "TimeBar" and Prism Shapes "Strip" and "Panel" to have them filled in and styled by the look (Style or Look); each is optional. For anything else, implement On Notification Changed. A new Blueprint starts with the ready layout.

## Settings

- `Style: PrismToastStyle`: The toast's design as an asset. When set, it replaces the Look below.
- `Look: PrismToastLook {if Style == nullptr}`

## Widgets a Blueprint of it can have, by name

- `Panel: PrismShape`
- `Strip: PrismShape`: A strip in the kind's colour.
- `Icon: PrismIcon`
- `TitleText: PrismText`
- `BodyText: PrismRichText`
- `TimeBar: PrismProgressBar`: Runs out with the notification's time.

## Functions

- `GetEffectiveLook() -> PrismToastLook`: The look in use: the style asset's, or the widget's own.
- `OnNotificationChanged(NewNotification: PrismNotification)`: Called after the notification was set or changed, for toasts with a layout of their own.
- `SetNotification(InNotification: PrismNotification)`: What it shows.
- `SetStyle(InStyle: PrismToastStyle)`: Uses a style asset for the toast's design. Null returns to the Look below.
- `GetNotification() -> PrismNotification`, `SetLook(InLook: PrismToastLook)`
