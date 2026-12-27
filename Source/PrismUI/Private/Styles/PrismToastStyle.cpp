#include "Styles/PrismToastStyle.h"

FPrismToastLook::FPrismToastLook()
{
	// A raised panel, as a dropdown's or a dialog's: the elevated surface, a thin border, a large shadow.
	Panel = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Surface.Elevated"))), FPrismCornerRadius(FName(TEXT("Radius.Md"))));
	FPrismStroke Border(FPrismColor(FName(TEXT("Border"))), 1.f, EPrismStrokeAlignment::Inside);
	Border.Width = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);
	Panel.Strokes.Add(Border);
	Panel.ShadowPreset = TEXT("Shadow.Lg");
}

const FPrismToastKindLook& FPrismToastLook::GetKind(EPrismNotificationKind Kind) const
{
	switch (Kind)
	{
	case EPrismNotificationKind::Success:
		return Success;
	case EPrismNotificationKind::Warning:
		return Warning;
	case EPrismNotificationKind::Error:
		return Error;
	default:
		return Info;
	}
}
