# PrismScrollBox

Parent: ScrollBox (engine)

The engine's Scroll Box with a Prism scroll bar. Children, slots, scrolling, wheel and touch handling, navigation and focus are the engine's Scroll Box, unchanged; its settings are all there. What Prism adds is the bar: a track and a thumb drawn as Prism shapes with theme tokens, that can grow under the pointer, sit beside the content or over its edge, and show always, only when there is something to scroll, or only for a moment after a scroll (Auto Hide). The engine's own bar settings are replaced by these. Wheel scrolling is animated by default. Prism Sections inside it, at any depth, are found by themselves: Scroll To Section moves to one, and the box tells which one is being read (On Active Section Changed) and marks it active. A Prism Tab Bar can be linked to it.

## Settings

- `Style: PrismScrollStyle`: A shared design. When set, it is used instead of the Look below.
- `Look: PrismScrollLook {if Style == nullptr}`: This widget's own design. Used when no Style asset is set.
- `BarVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide) = WhenNeeded`: When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll.
- `BarPlacement: EPrismScrollBarPlacement(Beside|Overlay) = Beside`: Beside the content (the content gets narrower) or over its edge (the content keeps its size).
- `BarGap: float = 4 [0..]`: Beside: space between the content and the bar. Overlay: space between the bar and the content's edge.
- `bShowEdgeShadows: bool = true`: Strips over the content at the edges that have more beyond them. Their look is the style's Edge Shadow.
- `bRightStickScroll: bool = true`: The gamepad's right stick scrolls (up and down, or left and right for a horizontal box) while focus is in the box or on it. For content with nothing focusable, such as a long text, turn on Is Focusable so the box can take focus.
- `RightStickSpeed: float = 1200 [0..] {if bRightStickScroll}`: Slate units per second with the stick tilted all the way. The same at any frame rate.
- `SectionOffset: float [0..]`: Space kept before a section scrolled to (above it, or left of it in a horizontal box). It is also where reading is measured: a section becomes the active one once its start passes this far into the box.
- `bEndSpaceForSections: bool`: Adds empty space after the content, just enough that the last section's start can also scroll to Section Offset. Every section is then read for as long as its own length, and choosing any section brings it to the top. Without it, sections that start too close to the end share the last stretch of the scroll. Only when the content is longer than the box.
- `bActiveSectionFollowsPointer: bool`: The section under the mouse pointer is the active one, and stays it when the pointer leaves the box, until the content is scrolled some other way. Between two sections the last one stays. Keyboard and gamepad are not changed.
- `ScrollTransition: PrismTransition`: How Scroll To Section moves the content. 0 seconds jumps there.
- `ThemeOverride: PrismTheme`: A theme for this widget. Empty follows the surrounding theme.

## Events

- `OnActiveSectionChanged(Section: PrismSection, SectionIndex: int32)`: The section being read changed. Section Index is the number of its top-level section (its tab's index), or -1.
- `OnSectionsChanged()`: Sections were added, removed or reordered.

## Functions

- `GetActiveSection() -> PrismSection`: The section being read: the deepest one, so a sub-section while the reader is in one. Null when there is none.
- `GetActiveSectionIndex() -> int32`: The number of the active section's top-level section (its tab's index), or -1.
- `GetParentSection(Section: PrismSection) -> PrismSection`: The section in this box that the section sits in, or null for a top-level section or one not in this box.
- `GetSections(bIncludeSubSections: bool) -> Array<PrismSection>`: The Prism Sections in the box in order: the top-level ones, or all, each followed by its sub-sections.
- `IsScrollingToSection() -> bool`: True while Scroll To Section is moving the content.
- `RefreshSections()`: Looks for the box's sections again and tells listeners (On Sections Changed). The box does this itself when its children change or its content changes size; call it after a change that does neither, such as a section's new title or Show As Sub-Tab for a linked tab bar.
- `ScrollToSection(Section: PrismSection, bAnimate: bool)`: Scrolls until the section's start is Section Offset past the start of the box, or as close as the content allows, and makes it the active section at once. With bAnimate it moves with Scroll Transition, and any other scroll (the wheel, the bar, the stick, focus moving) stops it there. Called before the box is laid out, it scrolls once it is.
- `ScrollToSectionIndex(SectionIndex: int32, bAnimate: bool)`: Scroll To Section for a top-level section by its number: 0 for the first. It is also its tab's index in a linked Prism Tab Bar.
- `SetActiveSection(Section: PrismSection)`: Makes a section (or a sub-section) the active one without scrolling: a linked Prism Tab Bar selects its tab, and On Active Section Changed is called. It stays until the content is scrolled, the focus or the pointer (Active Section Follows Pointer) moves to another section, or this is called again. None: back to the section being read.
- `SetActiveSectionFollowsPointer(bInFollows: bool)`: Turns Active Section Follows Pointer on or off.
- `SetThemeOverride(InTheme: PrismTheme)`: Sets a theme for this widget. Null follows the surrounding theme again.
- `SetBarPlacement(InPlacement: EPrismScrollBarPlacement(Beside|Overlay))`, `SetBarVisibility(InVisibility: EPrismScrollBarVisibility(Always|WhenNeeded|AutoHide))`, `SetLook(InLook: PrismScrollLook)`, `SetShowEdgeShadows(bInShow: bool)`, `SetStyle(InStyle: PrismScrollStyle)`
