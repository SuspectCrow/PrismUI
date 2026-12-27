#include "Styles/PrismTooltipStyle.h"

UPrismTooltipStyle::UPrismTooltipStyle()
{
	Panel = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface.Elevated"))), FPrismCornerRadius(FName(TEXT("Radius.Md"))));
	FPrismStroke Border(FPrismColor(FName(TEXT("Border"))), 1.f, EPrismStrokeAlignment::Inside);
	Border.Width = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);
	Panel.Strokes.Add(Border);
	Panel.ShadowPreset = TEXT("Shadow.Md");
}
