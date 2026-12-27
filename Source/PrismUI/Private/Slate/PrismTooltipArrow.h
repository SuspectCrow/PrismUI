#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"

class FSlateWindowElementList;
struct FGeometry;
struct FPrismShapeDesc;

/** The triangle on a tooltip's panel that points at the widget the tooltip belongs to. */
namespace PrismTooltipArrow
{
	/** The arrow's corners in the panel's space: where it leaves the panel (two points, the tip between them). */
	struct FTriangle
	{
		FVector2f BaseStart = FVector2f::ZeroVector;
		FVector2f Tip = FVector2f::ZeroVector;
		FVector2f BaseEnd = FVector2f::ZeroVector;
	};

	/**
	 * Placement is the side of the widget the tooltip is on, so the arrow is on the opposite side of the panel. Along is
	 * where on that side it should point from; it stays clear of the panel's rounded corners. Inset moves the base into the
	 * panel (out of it below 0) with the tip staying Length away from the panel's edge.
	 */
	FTriangle Compute(FVector2f PanelSize, float CornerRadius, EPrismTooltipPlacement Placement, float Along, float Length, float Width, float Inset);

	/** Paints the arrow in the colours the panel has there. Geometry is the panel's, in paint space. */
	void Paint(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FGeometry& Geometry, const FPrismShapeDesc& Panel, EPrismTooltipPlacement Placement, float Along, float Length, float Width, const FLinearColor& Tint);
}
