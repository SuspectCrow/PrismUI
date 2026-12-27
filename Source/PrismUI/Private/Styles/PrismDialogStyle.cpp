#include "Styles/PrismDialogStyle.h"

FPrismDialogLook::FPrismDialogLook()
{
	// The theme's Overlay colour: a see-through black that dims the screen.
	Backdrop = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Overlay"))));

	// A raised panel, one step above the Select's dropdown: the elevated surface, a thin border, a large shadow.
	Panel = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface.Elevated"))), FPrismCornerRadius(FName(TEXT("Radius.Lg"))));
	FPrismStroke Border(FPrismColor(FName(TEXT("Border"))), 1.f, EPrismStrokeAlignment::Inside);
	Border.Width = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);
	Panel.Strokes.Add(Border);
	Panel.ShadowPreset = TEXT("Shadow.Lg");
}
