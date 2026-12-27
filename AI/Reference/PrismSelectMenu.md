# PrismSelectMenu

Parent: UserWidget (engine)

The dropdown of a Prism Select: a panel with an optional search field and the list. It has one cursor, the highlight. Up and Down, Tab and Shift+Tab, the gamepad and the pointer all move it; Enter or the gamepad's accept button chooses the highlighted row; Escape or back closes the dropdown. Keyboard focus stays on the search field, or on the list when there is none, so it never moves to a row or out of the open dropdown. CommonUI turns the gamepad's accept button into a mouse click on the focused widget before any widget sees the key. Inside the dropdown that click would land on the search field or the middle of the list, so the dropdown takes such a click as accept on the highlighted row.
