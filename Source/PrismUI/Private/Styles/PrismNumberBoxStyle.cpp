#include "Styles/PrismNumberBoxStyle.h"

#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismTextInputStyle.h"

FPrismNumberBoxLook::FPrismNumberBoxLook()
{
	// The text input's frame: the number is a field too, and the two line up in a form.
	Frame = FPrismTextInputLook().Frame;

	Button = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Secondary);
	Button.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Sm")));
}
