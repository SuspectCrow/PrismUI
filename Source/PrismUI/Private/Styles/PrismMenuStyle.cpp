#include "Styles/PrismMenuStyle.h"

#include "Styles/PrismSelectStyle.h"

FPrismMenuLook::FPrismMenuLook()
{
	// The same raised panel and rows as a select's dropdown, so the two read as one family.
	const FPrismSelectLook Select;
	Panel = Select.Panel;
	Row = Select.Entry;

	// A check row shows its state in its mark; its text stays as it is.
	Row.Selected.bOverrideContentColor = false;
	// The highlight on a row that cannot be chosen.
	Row.Focused.bOverrideFills = true;
	Row.Focused.Fills = Row.Hovered.Fills;
}
