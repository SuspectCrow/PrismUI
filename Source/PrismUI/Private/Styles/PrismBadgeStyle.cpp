#include "Styles/PrismBadgeStyle.h"

FPrismBadgeLook::FPrismBadgeLook()
{
	Background = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Error"))), FPrismCornerRadius(FName(TEXT("Radius.Full"))));
}
