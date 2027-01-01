# Index of the reference

Written from the code by the PrismAgentReference commandlet: do not edit.

Each name is a page: `Reference/<name>.md`.

## Widgets

- PrismActionBar: A row of the actions the screen in front accepts, each with its key for the device in use: CommonUI's Bound Action Bar with Prism Action Buttons.
- PrismActionButton: One entry of a Prism Action Bar: the action's key on a chip, then its name ("Esc Back").
- PrismBadge: A small mark on something that has news: how many (unread messages, new items) or just a dot.
- PrismButton: A button drawn by Prism and driven by CommonUI.
- PrismButtonBase: What every clickable Prism control shares: it is a CommonUI button (input routing, focus, navigation, input actions, selection, button groups, sounds), it works without a Blueprint by building its own widget tree, it turns CommonUI's hover, press, focus, selection and enabled state into one set of Prism states, and it follows the theme.
- PrismCarousel: Pages in one place, one in front at a time: news on a main menu, a character or a map to choose, "how to play".
- PrismCheckBox: A check box: an independent on/off choice.
- PrismDialog: A dialog: a title, a body in rich text (theme tags work) and a row of buttons over a darkened screen.
- PrismIcon: An icon of the theme, by its name in the theme's Icons list: change the theme and the icon follows.
- PrismIndicator: The part of a check box, radio button or switch that shows "on": a small shape with a mark inside it.
- PrismIndicatorButton: An indicator with a label beside it: what a check box, a switch and a radio button have in common.
- PrismKeyHint: A key on a chip: "Esc", "Enter", "A".
- PrismKeySelector: Picks a key by pressing it, for a key binding row.
- PrismLayeredBar: One bar that shows a value with the things that change it: health with the part poison will take, a maximum lowered by hunger, the damage just taken fading out behind the fill.
- PrismListView: CommonUI's List View with a Prism scroll bar.
- PrismLoadingFill: The fill of a Prism Button whose Busy Mode is Fill: it grows from the left with Set Loading Progress.
- PrismMenu: An open menu on the viewport: what a right click on an item, a player or a map marker offers.
- PrismMenuRow: A row of a Prism Menu: an icon or a check mark, a text, and a key or a submenu arrow.
- PrismNumberBox: A number the player types or moves with "-" and "+": how many to buy, a field of view, a frame limit.
- PrismProgressBar: A progress bar with an independent track, fill and buffer.
- PrismRadioButton: A radio button: one choice out of several.
- PrismRadioGroup: A row or column of options of which one is selected.
- PrismReveal: Opens and closes its content: it grows to the content's height or shrinks to nothing, and what is below it moves along.
- PrismRichText: Rich text styled by the theme.
- PrismScreenStack: CommonUI's widget stack with a transition that comes from the theme.
- PrismScrollBox: The engine's Scroll Box with a Prism scroll bar.
- PrismSection: A titled part of a long page, such as one category of a settings menu: a background, a title, a description and a Named Slot "Content" for what the section holds.
- PrismSectionToggle: The clickable header of a Prism Section that opens and closes: only the ground that lights up and takes the focus.
- PrismSelect: A dropdown to choose one item, or several, from a list.
- PrismSelectAnchor: The menu anchor of a Prism Select.
- PrismSelectEntry: The row a Prism Select shows for an item when no Entry Class is set: the item's text and a check mark while the item is selected.
- PrismSelectHeader: The part of a Prism Select that is always visible: a button showing the current choice (or the placeholder) and an arrow that turns while the dropdown is open.
- PrismSelectList: The list inside a Prism Select's dropdown: a Prism List View that can be told its entry class from code and knows which select it belongs to.
- PrismSelectMenu: The dropdown of a Prism Select: a panel with an optional search field and the list.
- PrismShape: A shape with one optional child: background, card, panel, divider, image frame.
- PrismShapeBase: What every shape widget shares: one optional child, padding and alignment for it, size limits, a theme override and the Slate widget's lifetime.
- PrismSkeleton: A grey block that stands in for content still on its way: a skeleton screen.
- PrismSlider: A slider with an independent track, fill and thumb.
- PrismSpinner: A busy indicator for work of unknown length: a turning ring, or three dots lighting up in turn.
- PrismStateShape: A shape that changes its look with interaction state and animates between the looks.
- PrismStepper: Picks one of a few options by stepping through them: "< Medium >".
- PrismStepperArrow: An arrow of a Prism Stepper: a small button with an arrow head, designed by the stepper's look.
- PrismStepperPips: The position dots of a Prism Stepper: one per option, the selected one in another colour.
- PrismSwitch: A switch: the same on/off choice as a check box, shown as a thumb sliding in a track.
- PrismTabBar: A row of tabs, one of which is always selected, that can drive a Widget Switcher or a Prism Scroll Box.
- PrismText: Text that takes its font, size, line height, letter spacing and colour from a text style of the theme (Heading.Large, Body.Medium...).
- PrismTextInput: A text input with a frame drawn by the Prism shape renderer.
- PrismTileView: CommonUI's Tile View with a Prism scroll bar: a grid of entries, such as an inventory or a character roster.
- PrismToast: One notification on the screen: a strip in its kind's colour, an icon, a title, a body in rich text (theme tags work) and a bar that runs out with its time.
- PrismToastHost: The place where the player's notifications appear: they stack in a corner of the area this widget has.
- PrismTooltipArea: Gives the widget inside it a tooltip.
- PrismTooltipWidget: The widget a tooltip shows.

## Assets

- PrismBadgeStyle: A Prism Badge design as an asset, to share between badges.
- PrismButtonStyle: Everything that makes up a button's design: its looks per state, its label's text style and its measurements.
- PrismCarouselStyle: A shared design for Prism Carousels: assign it to many and edit it once.
- PrismDialogStyle: A shared design for Prism Dialogs: assign it to many and edit it once.
- PrismGradientPreset: A gradient's colours, shared: the stops and how they blend.
- PrismInteractiveStyle: The looks of something interactive: a resting look and what hover, press, focus, selection and the other states change.
- PrismKeyGlyphs: What each key is called on a Prism Key Hint: short names for the keyboard and mouse ("Esc", "LMB"), for gamepads in general ("A", "LB") and for gamepad families that name buttons their own way (PlayStation's cross and circle).
- PrismKeyHintStyle: A Prism Key Hint design as an asset, to share between hints and action bars.
- PrismKeySelectorStyle: A Prism Key Selector design as an asset, to share between the selectors of a settings screen.
- PrismLayeredBarStyle: A shared layered bar design: one asset per kind of bar (health with poison and a hunger cap, stamina with a weight cap).
- PrismMenuStyle: A shared design for Prism Menus: assign it to many and edit it once.
- PrismNumberBoxStyle: A shared design for Prism Number Boxes: assign it to many and edit it once.
- PrismProgressBarStyle
- PrismScrollStyle
- PrismSectionStyle: A shared design for Prism Sections: assign it to many and edit it once.
- PrismSelectStyle: A shared design for Prism Selects: assign it to many and edit it once.
- PrismShapeStyle: The look of a shape: fills, corner radii, strokes, shadows.
- PrismSkeletonStyle
- PrismSliderStyle
- PrismSpinnerStyle
- PrismStepperStyle: A shared design for Prism Steppers: assign it to many and edit it once.
- PrismStyleAsset: Base of every Prism style asset.
- PrismTextInputStyle
- PrismTextStyle: The design of a text: its text style token, colour, shadows and material.
- PrismTheme: A theme: every design value of the UI in one asset.
- PrismToastStyle: A shared design for Prism Toasts: give it to a Prism Toast Host or to a toast's Blueprint.
- PrismToggleStyle: The design of a check box, a switch or a radio button: the box or track with its looks per state, the mark inside it, and the label beside it.
- PrismTooltipStyle: The design of a Prism Tooltip: its panel, its texts and an arrow that points at the widget it belongs to.

## Nodes, subsystems, components and settings

- PrismCommonButtonStyle: The CommonUI button style Prism buttons use.
- PrismInputSubsystem: Gives every local player the UI's input mappings (Project Settings > Prism UI > UI Mapping Context): the keys of accept and back that CommonUI and the Prism action bar look up.
- PrismMenuComponent: Gives the widget it is added to a context menu: Add Component > Prism Menu in the Widget Blueprint's Details panel.
- PrismMenuItem: One line of a Prism Menu.
- PrismNotificationLibrary: Notifications from a Blueprint graph (see Prism Notification Subsystem).
- PrismNotificationSubsystem: The notifications of one local player: which are shown, for how long, and where.
- PrismSelectOption: A ready-made item for a Prism Select: a label, a value to tell options apart, and room for anything else.
- PrismShowConfirmAction: The Show Prism Confirm node: a yes / no question that goes on from Yes or from No.
- PrismShowDialogAction: The Show Prism Dialog node: opens a dialog and goes on from On Result when a button is chosen.
- PrismShowMenuAction: The Show Prism Menu node: opens a menu and goes on from On Chosen with the chosen row, or from On Cancelled.
- PrismThemeLibrary: Blueprint access to themes and tokens, plus the token lists the details panel shows in its dropdowns.
- PrismThemeSubsystem: Holds the themes of one running game: the active theme and, optionally, a theme per local player.
- PrismTooltipComponent: Gives the widget it is added to a tooltip: Add Component > Prism Tooltip in the Widget Blueprint's Details panel.
- PrismTooltipPresenter: Shows a tooltip for one widget: the behaviour that Prism Tooltip Area and the Prism Tooltip component share.
- PrismUIActions: Blueprint nodes for a screen's own input actions: "Delete" on a save slot, "Details" on an item.
- PrismUISettings: Project-wide Prism UI settings (Project Settings > Plugins > Prism UI).

## Types inside them

- PrismBadgeLook: The design of a Prism Badge: the pill behind the count, the count's text, and the dot's size.
- PrismBarLayer: One layer of a Prism Layered Bar: what range of the bar it covers and how it looks.
- PrismBarMarker: A marker whose place on the bar the game sets by name (Set Marker Value): the stamina an action needs, a threshold.
- PrismBarMarkerLook: How a marker line across a Prism Layered Bar looks.
- PrismButtonSounds: The sounds of a clickable control, as sound tokens of the theme (Sound.*).
- PrismCarouselLook: The design of a Prism Carousel: how its pages move, the two arrows and the position dots.
- PrismColor: A colour that is either a theme token or a fixed value.
- PrismColorAdjust: Changes the colours a shape already has instead of naming new ones: lighter, darker, greyer, another hue, or mixed toward a colour.
- PrismCornerRadius: Corner radii.
- PrismCornerTokens: A theme number token for each corner, laid over plain radii.
- PrismDialogButton: One button of a Prism Dialog.
- PrismDialogLook: The design of a Prism Dialog: the darkened screen behind it, its panel, its texts, its buttons' spacing and how it comes and goes.
- PrismEasingCurve: An easing curve for interaction animations.
- PrismFill: One fill layer of a shape: a colour, a gradient or an image.
- PrismFontFamily: A font family of the theme (Primary, Display, Monospace...).
- PrismGamepadGlyphs: The glyphs of one family of gamepads (PlayStation, Switch...), used when CommonUI reports one of its names.
- PrismGradient: A gradient by itself, for what is not a shape: a Prism Text's letters in its Gradient colour mode.
- PrismGradientStop
- PrismInteractiveLook: The looks of an interactive widget: one resting look and what each state changes.
- PrismKeyGlyph: How one key is shown on a Prism Key Hint or Key Selector: its icon when it has one, else its text.
- PrismKeyHintLook: The design of a Prism Key Hint: the chip, the key's text in it and the strip that fills while a key is held.
- PrismKeySelectorLook: The design of a Prism Key Selector: a button around a key chip.
- PrismLayeredBarLook: The design of a layered bar: a track and the layers drawn inside it, bottom to top.
- PrismLook: The look of a widget in one state: its shape, the colour of its content and a render transform.
- PrismLookOverride: What one interaction state changes.
- PrismMenuLook: The design of a Prism Menu and of the submenus it opens: the panel, its rows, headings and separators.
- PrismNamedStyle: A widget's hold on a style its theme names (the theme's Styles list).
- PrismNotification: Something to tell the player in a corner of the screen, without stopping them.
- PrismNumberBoxLook: The design of a Prism Number Box: the frame, the number and the "-" and "+" buttons.
- PrismPadding: Space on each side.
- PrismProgressBarLook: The design of a progress bar.
- PrismScalar: A number that is either a theme token (Radius.Md, Spacing.4, Border.Thin...) or a fixed value.
- PrismScrollLook: The design of a scroll bar: a track, a thumb with looks per state, and how thick they are.
- PrismSectionLook: The design of a Prism Section: its background, the spacing around and between its parts and its texts.
- PrismSelectLook: The design of a Prism Select: the header (the field that is always visible), the dropdown's panel and its rows.
- PrismShadow: One shadow of a shape.
- PrismShadowPreset: A named list of shadows, used as one unit (Shadow.Sm, Shadow.Md...).
- PrismShapeAppearance: Everything a shape draws: fills, corner radii, strokes, shadows and background blur.
- PrismSideTokens: A theme number token for each side, laid over plain numbers.
- PrismSizeConstraints: Size limits built into Prism widgets, so a Size Box wrapper is not needed for them.
- PrismSkeletonLook: The design of a skeleton block: its colours, corners and motion.
- PrismSliderLook: The design of a slider: a track, the filled part of it, and a thumb with looks per state.
- PrismSpinnerLook: The design of a spinner: what it draws, its size, colours and speed.
- PrismStepperLook: The design of a Prism Stepper: the field around the value, the two arrows and the position dots.
- PrismStroke: One stroke of a shape.
- PrismSubTabLevel: How a Prism Tab Bar makes the sub-tabs of one level.
- PrismTextEffects: What is drawn besides the letters' colour: shadows under the text, and a material the letters are drawn with.
- PrismTextInputLook: The design of a text input.
- PrismTextShadow: One shadow of a text, as in CSS text-shadow: its kind, where it sits, how soft it is and its colour.
- PrismToastItem: A toast on its way in, on screen or on its way out.
- PrismToastKindLook: What a kind of notification looks and sounds like.
- PrismToastLook: The design of a Prism Toast: its panel, its texts, its icon and time bar, what each kind looks like and how it comes and goes.
- PrismTooltipContent: What a tooltip says.
- PrismTooltipSettings: What a tooltip says and how it behaves.
- PrismTransition: How a widget moves from one look to the next: hover in, press, select, theme switch.
- PrismTypography: A text style: Heading.Large, Body.Medium, Label.Small...
