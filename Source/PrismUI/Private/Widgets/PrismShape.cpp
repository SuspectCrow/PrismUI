#include "Widgets/PrismShape.h"

#include "Core/PrismTheme.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismStyleAsset.h"

UPrismShape::UPrismShape(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A new shape is visible right away: a surface-coloured rounded panel.
	Appearance.Fills.Emplace(FPrismColor(FName(TEXT("Surface"))));
	Appearance.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Md")));
}

void UPrismShape::ApplyAppearance(bool bAnimate)
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
	const FPrismShapeAppearance& Source = Style ? Style->Appearance : Appearance;
	FPrismShapeDesc Desc;
	Source.Resolve(Theme, Desc);
	MyShape->SetShape(Desc);
}

void UPrismShape::SetStyle(UPrismShapeStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		RefreshAppearance(/*bAnimate*/ false);
	}
}

void UPrismShape::SetAppearance(const FPrismShapeAppearance& InAppearance)
{
	Appearance = InAppearance;
	RefreshAppearance(/*bAnimate*/ false);
}

void UPrismShape::SetFillColor(const FPrismColor& InColor)
{
	Appearance.Fills.Reset();
	Appearance.Fills.Emplace(InColor);
	RefreshAppearance(/*bAnimate*/ false);
}
