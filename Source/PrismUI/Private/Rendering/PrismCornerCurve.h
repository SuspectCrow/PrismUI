#pragma once

#include "CoreMinimal.h"

/** The outlines a corner can have and what each needs of its own. Private to the module; used by FRoundedRect. */
namespace PrismGeom
{
	/** How a shape's corners run between their two sides. The default is a circular arc. */
	struct FCornerStyle
	{
		/** A straight cut instead of an arc. */
		bool bCut = false;

		/** 0 to 1: how far the arc eases into its sides, as Figma's corner smoothing. Not used by a cut. */
		float Smoothing = 0.f;
	};

	/**
	 * One corner's outline as factors, so one table serves corners of any size.
	 *
	 * X belongs to the side the outline leaves and Y to the side it arrives at. A point lies this far from the corner's
	 * inner anchor (Reach in from both sides), toward each of the two: OnReach * Reach + OnRadius * Radius + OnGrowth * Growth.
	 */
	struct FCornerPoint
	{
		FVector2f OnReach;
		FVector2f OnRadius;
		FVector2f OnGrowth;
	};
	typedef TArray<FCornerPoint, TInlineAllocator<65>> FCornerCurve;

	/** Fills in Segments + 1 points. Smoothing is what this corner has room for, not what the style asks for. */
	void BuildCornerCurve(bool bCut, float Smoothing, int32 Segments, FCornerCurve& OutCurve);

	/**
	 * The legs of a cut (X along the horizontal side, Y along the vertical one) after the vertical side moved in by
	 * AmountX and the horizontal one by AmountY. The cut moves in by the same amounts, so a stroke is as thick along it as
	 * along the sides, and between two different widths it tapers. A corner without a cut stays without one.
	 */
	FVector2f InsetCutLegs(FVector2f Legs, float AmountX, float AmountY);

	/**
	 * How much of a gaussian-blurred corner triangle covers a point. Point is measured from the triangle's right angle,
	 * inward along its legs.
	 */
	float BlurredCutCoverage(FVector2f Point, FVector2f Legs, float Sigma);
}
