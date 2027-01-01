# PrismSection

Parent: UserWidget (engine)

A titled part of a long page, such as one category of a settings menu: a background, a title, a description and a Named Slot "Content" for what the section holds. Put sections in a Prism Scroll Box, at any depth, and the box finds them: it can scroll to one, tells which one is being read, and marks that one active (its background shows the look's Selected state). A section inside another section's Content is a sub-section. A Prism Tab Bar linked to the box makes a tab for each top-level section. With Collapsible the player opens and closes it by its header. A closed section keeps its tab, and scrolling to it (from the tab, or with Scroll To Section) opens it. As it is, it builds a ready layout. For a design of your own make a Blueprint from it (a new one starts with the ready layout) and use that Blueprint everywhere: name a Prism State Shape "Background", Prism Texts "TitleText" and "DescriptionText" and a Named Slot "Content" to have them filled and styled; each is optional. So are the parts of a section that closes: a button "Toggle" (a Prism Section Toggle, or any Prism Button), a Prism Indicator "Arrow" and a Prism Reveal "ContentReveal" around the content; without a reveal the content goes at once. The look (Style or Look) drives the parts it knows by name; rename a part to design it by hand. Is Section Active and On Active Changed tell a Blueprint design when to show the active state its own way.

## Settings

- `Title: Text`: What the section is called: its heading, and the label of its tab in a linked Prism Tab Bar.
- `Description: Text`: A line or two under the title. Empty shows none.
- `bShowAsSubTab: bool`: For a section inside another section: a Prism Tab Bar that makes its tabs from the scroll box's sections gives it a tab of its own, under its parent's tab (indented in a vertical bar). Top-level sections always have a tab.
- `bCollapsible: bool`: The player can open and close the section by clicking its header, or with the gamepad's accept on it.
- `bExpanded: bool = true {if bCollapsible}`: Whether a Collapsible section is open. A view model can bind to it both ways, to keep it for the next time. In the designer a closed section opens while something in its content is selected.
- `Style: PrismSectionStyle`: The section's design as an asset. When set, it replaces the Look below.
- `StyleName: Name {if Style == nullptr}`: A style the theme has by this name (its Styles list), so another theme can give the section another design. None, or a name the theme does not have: the theme's Section.Default while the Look below is unchanged, or else the Look. Not used while a Style is set.
- `Look: PrismSectionLook {if Style == nullptr}`: This section's own design. Used when no Style asset is set.
- `bPreviewActive: bool`: Shows the active look in the designer, to design it without running the game. Not used at runtime.

## Widgets a Blueprint of it can have, by name

- `Background: PrismStateShape`
- `TitleText: PrismText`
- `DescriptionText: PrismText`
- `Content: NamedSlot`: Holds the section's content. Its name is the slot's name: the engine fills Named Slots by the property's name.
- `Toggle: CommonButtonBase`: What opens and closes a Collapsible section. Hidden in one that is not.
- `Arrow: PrismIndicator`: Shows whether a Collapsible section is open: its Selected state. Hidden in one that is not Collapsible.
- `ContentReveal: PrismReveal`: Opens and closes the content. Without one the content is there or not.

## Events

- `OnExpandedChanged(bExpanded: bool)`: The section was opened or closed, by the player or from code.

## Functions

- `BP_OnActiveChanged(bActive: bool) node "On Active Changed"`: The section became active or stopped being active. For a Blueprint design's own way of showing it.
- `GetEffectiveLook() -> PrismSectionLook`: The look in use: the style asset's, or the widget's own.
- `IsExpanded() -> bool`: Whether a Collapsible section is open. One that is not Collapsible shows its content either way.
- `IsSectionActive() -> bool`: True while this section, or a sub-section inside it, is the one being read in its Prism Scroll Box.
- `SetCollapsible(bInCollapsible: bool)`: Lets the player open and close the section by its header. Without it the content always shows.
- `SetExpanded(bInExpanded: bool)`: Opens (true) or closes a Collapsible section. On Expanded Changed fires when that is a change.
- `SetShowAsSubTab(bInShowAsSubTab: bool)`: Sets Show As Sub-Tab. Then call Refresh Sections on the Prism Scroll Box, so a linked tab bar remakes its tabs.
- `SetStyle(InStyle: PrismSectionStyle)`: Uses a style asset for the section's design. Null returns to the Style Name, else the theme's default style, else the Look below.
- `SetStyleName(InName: Name)`: Uses a style the theme has by this name. None returns to the Look.
- `GetDescription() -> Text`, `GetShowAsSubTab() -> bool`, `GetTitle() -> Text`, `IsCollapsible() -> bool`, `SetDescription(InDescription: Text)`, `SetLook(InLook: PrismSectionLook)`, `SetTitle(InTitle: Text)`
