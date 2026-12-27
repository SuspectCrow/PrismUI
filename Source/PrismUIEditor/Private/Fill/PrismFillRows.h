#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class FPrismFillEdit;

/** Lines of the fill window: a name at the left and its control. */
namespace PrismFillRows
{
	/** At both sides of the window. */
	constexpr float Margin = 14.f;
	constexpr float Gap = 10.f;

	TSharedRef<SWidget> MakeRow(const FText& Name, const TSharedRef<SWidget>& Control, TAttribute<EVisibility> Visibility = EVisibility::Visible, const FText& Tooltip = FText::GetEmpty());

	/** How an image or a material lies on the shape and what colours it: fit, tile size, slices, tint. */
	TSharedRef<SWidget> MakePlacement(const TSharedRef<FPrismFillEdit>& Fill);

	/** The colour's hex; the swatch opens the editor's full colour picker. */
	TSharedRef<SWidget> MakeHexBox(const TSharedRef<FPrismFillEdit>& Fill);
}
