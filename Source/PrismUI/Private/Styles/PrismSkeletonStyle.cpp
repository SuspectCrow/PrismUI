#include "Styles/PrismSkeletonStyle.h"

FPrismSkeletonLook::FPrismSkeletonLook()
	// The quiet colour of a secondary control, lighting up to its hover colour: visible on the theme's surfaces in
	// both the dark and the light theme, never louder than real content.
	: Color(FName(TEXT("Secondary")))
	, HighlightColor(FName(TEXT("Secondary.Hover")))
	, CornerRadius(FName(TEXT("Radius.Sm")))
{
}
