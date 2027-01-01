#include "Styles/PrismDragStyle.h"

#include "Styles/PrismTooltipStyle.h"

namespace PrismDragStylePrivate
{
	/** The tint over a place: the tile under it stays readable. */
	constexpr float PlaceFillOpacity = 0.3f;

	FPrismShapeAppearance MakePlace(const TCHAR* Fill, const TCHAR* Line)
	{
		FPrismShapeAppearance Place = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(Fill), PlaceFillOpacity), FPrismCornerRadius(FName(TEXT("Radius.Md"))));
		FPrismStroke& Stroke = Place.Strokes.Emplace_GetRef(FPrismColor(FName(Line)), 2.f);
		Stroke.Width = FPrismScalar(FName(TEXT("Border.Thick")), 2.f);
		return Place;
	}
}

FPrismDragLook::FPrismDragLook()
{
	using namespace PrismDragStylePrivate;
	Carried = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface.Elevated"))), FPrismCornerRadius(FName(TEXT("Radius.Md"))));
	Carried.ShadowPreset = TEXT("Shadow.Lg");
	Allowed = MakePlace(TEXT("Primary"), TEXT("Focus"));
	Refused = MakePlace(TEXT("Error"), TEXT("Error"));
}
