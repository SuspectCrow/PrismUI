#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismCornerCurve.h"

/**
 * Geometry helpers of the shape mesh builder. Private to the module: the public surface is FPrismShapeMeshBuilder.
 *
 * Everything works on rounded rectangles described analytically (a rect plus four elliptical corner radii), so an
 * inset or outset of a shape is another exact rounded rectangle and never an approximation of offset vertices. A cut
 * corner is as exact. Of a smoothed one the arc and both ends are, and the easing between them is a new bezier.
 */
namespace PrismGeom
{
	/** Side indices, in the order FMargin stores them. */
	enum ESide : uint8
	{
		Side_Left = 0,
		Side_Top = 1,
		Side_Right = 2,
		Side_Bottom = 3
	};

	struct FRoundedRect
	{
		FVector2f Min = FVector2f::ZeroVector;
		FVector2f Max = FVector2f::ZeroVector;

		/**
		 * Top-left, top-right, bottom-right, bottom-left. X and Y radii differ only on inset contours of uneven strokes.
		 * On a cut corner these are the cut's two legs.
		 */
		FVector2f Radii[4] = { FVector2f::ZeroVector, FVector2f::ZeroVector, FVector2f::ZeroVector, FVector2f::ZeroVector };

		/** What a smoothed corner takes of its sides beyond the radius, the same on every contour of a shape. */
		float Easing[4] = { 0.f, 0.f, 0.f, 0.f };

		/** How smooth each corner is: the style's smoothing, or as much as the sides have room for. */
		float Smoothing[4] = { 0.f, 0.f, 0.f, 0.f };

		/** An arc around a cut corner, from GrowRounded. The other corners grow their radius. */
		FVector2f Growth[4] = { FVector2f::ZeroVector, FVector2f::ZeroVector, FVector2f::ZeroVector, FVector2f::ZeroVector };

		FCornerStyle Style;

		/**
		 * A shape at the origin. Radii that do not fit are scaled down together, as CSS does. Smoothing gives way before
		 * a radius does, as in Figma: a full radius is a half circle.
		 */
		static FRoundedRect Make(FVector2f Size, const FVector4f& CornerRadii, const FCornerStyle& InStyle = FCornerStyle());

		/**
		 * Moves each side inward by the given amount (negative moves it outward) and adjusts the radii to match.
		 * A corner that is sharp stays sharp when the shape grows: that is how Figma and CSS treat outside strokes
		 * and shadow spread.
		 */
		FRoundedRect Inset(float Left, float Top, float Right, float Bottom) const;

		/** Grows (positive) or shrinks (negative) every side by the same amount. */
		FRoundedRect Offset(float Amount) const { return Inset(-Amount, -Amount, -Amount, -Amount); }

		/**
		 * Moves each side outward by the given amount and rounds the corners as they grow, sharp ones included, by at
		 * most MaxCornerGrowth: with equal amounts this is the outline of everything within that distance of the
		 * shape. Shadow bands follow these outlines.
		 */
		FRoundedRect GrowRounded(float Left, float Top, float Right, float Bottom, float MaxCornerGrowth) const;

		FRoundedRect Translated(FVector2f Delta) const;

		/** How far along its two sides a corner reaches: the straight edges start there. */
		FVector2f GetReach(int32 Corner) const { return Radii[Corner] + FVector2f(Easing[Corner]) + Growth[Corner]; }

		FVector2f GetSize() const { return Max - Min; }
		FVector2f GetCenter() const { return (Min + Max) * 0.5f; }
		/** The longest reach of a corner. */
		float GetMaxRadius() const;
		bool HasRoundedCorners() const { return GetMaxRadius() > 0.f; }
		bool IsEmpty() const { return Max.X <= Min.X || Max.Y <= Min.Y; }

		/**
		 * Signed distance to the edge: negative inside. Exact for circular corners (uses the X radii); a smoothed corner
		 * counts as the circle it is made from, which is off by at most 3 % of the radius. Not for cut corners.
		 */
		float SignedDistance(FVector2f Point) const;

	private:
		void FitRadii();
		void FitSmoothing();
		/** Two cuts that meet before their side: the side moves in to the point where they do. */
		void FitCuts();
	};

	/** Extra points on the four straight edges (top, right, bottom, left), as sorted parameters in (0, 1). */
	struct FEdgeSubdivision
	{
		TArray<float, TInlineAllocator<8>> Params[4];

		int32 Num() const { return Params[0].Num() + Params[1].Num() + Params[2].Num() + Params[3].Num(); }
		void AddUnique(int32 Edge, float Param);
		/** Two points Gap apart (as a parameter) around Param, so a colour can jump there instead of fading to the next point. */
		void AddHardCut(int32 Edge, float Param, float Gap);
		void Sort();
	};

	/**
	 * A closed, convex, clockwise outline of a rounded rect.
	 *
	 * Two contours built with the same segment count and subdivision have the same number of points in the same order,
	 * which is what lets rings (strokes, fringes, shadow bands) be stitched between them point by point.
	 */
	struct FContour
	{
		TArray<FVector2f, TInlineAllocator<160>> Points;
		/** Side (ESide) that the segment starting at each point belongs to. Corners split at the middle of their arc. */
		TArray<uint8, TInlineAllocator<160>> Sides;

		int32 Num() const { return Points.Num(); }
	};

	void BuildContour(const FRoundedRect& Rect, int32 CornerSegments, const FEdgeSubdivision* Subdivision, FContour& OutContour);

	/** The two end points of straight edge 0..3 (top, right, bottom, left) of a rect. */
	void GetStraightEdge(const FRoundedRect& Rect, int32 Edge, FVector2f& OutStart, FVector2f& OutEnd);

	/** Segments per corner so that the outline strays less than a tenth of a pixel from the true arc. */
	int32 ComputeCornerSegments(float RadiusInPixels);

	typedef TArray<FVector2f, TInlineAllocator<192>> FPolygon;

	/** Sutherland-Hodgman: keeps the part of a convex polygon where Dot(Point, Normal) >= Distance. */
	void ClipPolygon(const FPolygon& In, FVector2f Normal, float Distance, FPolygon& Out);

	float Erf(float X);

	/** Share of a unit gaussian that lies below X (X in standard deviations). */
	inline float GaussianCdf(float X)
	{
		return 0.5f * (1.f + Erf(X * UE_INV_SQRT_2));
	}

	/**
	 * How much of a gaussian-blurred rounded rect covers a point (0..1).
	 *
	 * Sharp-cornered rects use the exact separable solution, and cut ones that less the blurred corners. Rounded ones use
	 * the distance to the edge, scaled so the centre of a shape smaller than the blur is not over-dark.
	 */
	struct FBlurredRect
	{
		FBlurredRect(const FRoundedRect& InRect, float InSigma);

		float Coverage(FVector2f Point) const;

	private:
		FRoundedRect Rect;
		float Sigma;
		float Peak;
		/** No arcs: the box, less any cut corners. */
		bool bStraight;
	};
}
