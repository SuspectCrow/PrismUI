#include "Styles/PrismKeySelectorStyle.h"

#include "Styles/PrismBuiltInStyles.h"

FPrismKeySelectorLook::FPrismKeySelectorLook()
{
	// A border and no fill, tinted with the accent while it waits for a key: the outline button's look.
	Button = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Outline);
	ComboSeparator = INVTEXT(" + ");
}
