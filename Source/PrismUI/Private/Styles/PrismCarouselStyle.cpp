#include "Styles/PrismCarouselStyle.h"

#include "Styles/PrismBuiltInStyles.h"

FPrismCarouselLook::FPrismCarouselLook()
{
	// A round button that stays readable over any picture: the outline button on the surface colour.
	Arrow = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Outline);
	Arrow.Normal.Shape.Fills.Reset();
	Arrow.Normal.Shape.Fills.Emplace(FPrismColor(FName(TEXT("Surface"))));
	Arrow.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Full")));
	Arrow.Disabled.bOverrideOpacity = true;
	Arrow.Disabled.Opacity = 0.5f;

	Frame.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Lg")));
	Frame.Focused.AddedStrokes = Arrow.Focused.AddedStrokes;

	DotColor = FPrismColor(FName(TEXT("Text.Disabled")));
	HoveredDotColor = FPrismColor(FName(TEXT("Text.Secondary")));
	ActiveDotColor = FPrismColor(FName(TEXT("Primary")));
}
