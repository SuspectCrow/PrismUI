#include "Styles/PrismStepperStyle.h"

#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismSelectStyle.h"

FPrismStepperLook::FPrismStepperLook()
{
	// The select's field, so the two line up in a settings list. The field itself is not a button: it does not light up
	// under the pointer or when pressed, only its arrows do.
	Field = FPrismSelectLook().Header;
	Field.Hovered = FPrismLookOverride();
	Field.Pressed = FPrismLookOverride();

	Arrow = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Ghost);

	PipColor = FPrismColor(FName(TEXT("Text.Disabled")));
	SelectedPipColor = FPrismColor(FName(TEXT("Primary")));
}
