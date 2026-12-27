# PrismTabBar

Parent: PrismRadioGroup (its page has the inherited settings)

A row of tabs, one of which is always selected, that can drive a Widget Switcher or a Prism Scroll Box. It is a Prism Radio Group laid out in a row with a required selection, so everything said there holds: any CommonUI button can be a tab, placed in the designer or added at run time. Link a Widget Switcher and the selected tab's index becomes the switcher's active page. Link a Prism Scroll Box and each tab stands for one of its top-level Prism Sections: choosing a tab scrolls to its section, and scrolling selects the tab of the section being read. Next and previous (for shoulder buttons or keys) are plain functions: bind them to whatever input the screen uses.

## Settings

- `TabContentAlignment: EPrismContentAlignment(Left|Center|Right) = Center`: Where the label stands in the tabs the bar makes itself. Left suits a vertical bar, whose tabs are all as wide.
- `SubTabIndent: float = 16 [0..]`: In a vertical bar made from a scroll box's sections: space before a sub-section's tab, for each level it is in.
- `bOnlyActiveSubTabs: bool`: In a bar made from a scroll box's sections: only the sub-tabs of the section being read show (all levels of them, down to the one being read). Off: every sub-tab always shows.
- `bParentTabsLookSelected: bool`: While a sub-tab is selected, the tab it belongs to shows the Selected look too. For tabs that are Prism controls.
- `SubTabLevels: Array<PrismSubTabLevel>`: How sub-tabs made from a scroll box's sections are made, by level: the first entry for the sub-tabs of a top-level section, the second for theirs. Levels deeper than the list use its last entry. Empty: like the other tabs.

## Functions

- `AddTab(Label: Text, Content: Widget) -> CommonButtonBase`: Adds a tab. With a linked switcher, Content (when given) is added to the switcher as the tab's page. Returns the tab's button.
- `SetLinkedScrollBox(InScrollBox: PrismScrollBox)`: The scroll box whose sections the tabs stand for: choosing a tab scrolls to its section, and scrolling selects the tab of the section being read (or of the nearest section around it that has a tab). A tab bar with no tabs when it is linked makes one per top-level section, labelled with the section's Title, plus one under its parent's tab for each sub-section with Show As Sub-Tab, and keeps them in step as sections come and go. Tabs placed by hand stand for the top-level sections, matched by index. Null unlinks.
- `SetLinkedSwitcher(InSwitcher: WidgetSwitcher)`: The switcher whose active page follows the selected tab. Pages are matched to tabs by index.
- `GetLinkedScrollBox() -> PrismScrollBox`, `GetLinkedSwitcher() -> WidgetSwitcher`, `SelectNextTab(bWrap: bool)`, `SelectPreviousTab(bWrap: bool)`
