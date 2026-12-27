#include "Styles/PrismKeyHintStyle.h"

FPrismKeyHintLook::FPrismKeyHintLook()
{
	// A key cap: the plain surface with a strong border and small corners, readable over any panel.
	Chip = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface"))), FPrismCornerRadius(FName(TEXT("Radius.Sm"))));
	FPrismStroke Border(FPrismColor(FName(TEXT("Border.Strong"))), 1.f, EPrismStrokeAlignment::Inside);
	Border.Width = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);
	Chip.Strokes.Add(Border);

	ChipSeparator = INVTEXT("+");

	// The accent colour, faint enough for the text to stay readable over it.
	HoldFill = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Primary")), 0.35f), FPrismCornerRadius(FName(TEXT("Radius.Sm"))));
}
