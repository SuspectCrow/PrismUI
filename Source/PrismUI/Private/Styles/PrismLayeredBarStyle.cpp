#include "Styles/PrismLayeredBarStyle.h"

FPrismBarLayer::FPrismBarLayer()
{
	// A pill in the theme's main colour, the same shape as the default track.
	Look = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Primary"))), FPrismCornerRadius(FName(TEXT("Radius.Full"))));
}

FPrismBarMarkerLook::FPrismBarMarkerLook()
{
	// A thin line in the text colour, faint enough not to compete with the layers.
	Look = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Text.Primary")), 0.5f));
}

FPrismLayeredBarLook::FPrismLayeredBarLook()
{
	// Out of the box it looks like a Prism Progress Bar: a pill track with one fill, named so the game can set it.
	Track = FPrismShapeAppearance::MakeSolid(FPrismColor(FName(TEXT("Secondary"))), FPrismCornerRadius(FName(TEXT("Radius.Full"))));

	FPrismBarLayer& Value = Layers.AddDefaulted_GetRef();
	Value.Name = TEXT("Value");
	Value.Kind = EPrismBarLayerKind::Fill;
}
