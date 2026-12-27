# PrismSkeleton

Parent: ContentWidget (engine)

A grey block that stands in for content still on its way: a skeleton screen. Wrap a real widget in it (right-click > Wrap With > Prism Skeleton): while active, the block takes that widget's place and size, and the widget is hidden without losing its layout, so it cannot be clicked or focused. Without a child it is a block of Min Size, for lines that have no widget of their own yet. Turn one on with Set Active, or every skeleton inside a screen at once with Set Skeletons Active.

## Settings

- `Style: PrismSkeletonStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismSkeletonLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `Shape: EPrismSkeletonShape(Rounded|Circle) = Rounded`: Rounded for text, buttons and pictures; Circle for avatars: the largest circle that fits, in the middle. Per block, so one style serves both.
- `MinSize: Vector2D`: Without a child, the block's size. With one, it is used only on an axis where the child has no size of its own, so an empty text (no width yet) is not a sliver while a picture keeps its own shape.
- `bActive: bool`: Shows the block in place of the content. Tick it in the designer to see the skeleton without running.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Functions

- `SetActive(bInActive: bool)`: Shows the block in place of the content (true) or the content again (false).
- `SetSkeletonsActive(Root: Widget, bInActive: bool)`: Turns on or off every Prism Skeleton inside Root: its children, theirs, and the widgets of user widgets placed in it. Root itself counts if it is one. Rows a List View makes are not searched: give each row's Blueprint its own call. Called from a widget's graph, Root defaults to that widget.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `IsActive() -> bool`, `SetLook(InLook: PrismSkeletonLook)`, `SetMinSize(InMinSize: Vector2D)`, `SetShape(InShape: EPrismSkeletonShape(Rounded|Circle))`, `SetStyle(InStyle: PrismSkeletonStyle)`
