#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"

struct FPrismGradientEdit;
struct FPrismGradientShape;

/** The box a gradient spans, on the surface its line is drawn on. The widget can be zoomed, scaled and turned there. */
struct FPrismGradientBox
{
	/** The box's own size; everything about the gradient is measured in it. */
	FVector2D Size = FVector2D(1.0, 1.0);
	/** The box's top left corner on the surface, and what one unit to the right and one down are there. */
	FVector2D Origin = FVector2D::ZeroVector;
	FVector2D AxisX = FVector2D(1.0, 0.0);
	FVector2D AxisY = FVector2D(0.0, 1.0);

	FVector2D ToSurface(const FVector2D& Point) const { return Origin + AxisX * Point.X + AxisY * Point.Y; }
	FVector2D FromSurface(const FVector2D& Point) const;
	bool IsValid() const;
};

/** What can be taken hold of on the line. */
enum class EPrismGradientPart : uint8
{
	None,
	/** The colour square of a stop. */
	Stop,
	/** The ends of a linear gradient's line: at its first and its last stop. */
	Start,
	End,
	Center,
	RadiusX,
	RadiusY,
	/** Where an angular gradient starts. */
	Angle,
	/** Between the stops: a click adds one. */
	Line
};

/**
 * Where a gradient's stops and handles lie in its box, and what a drag of one of them makes of the gradient: the reverse of
 * FPrismPaint::LinearT, RadialT and AngularT. No widgets, so tests check it by itself.
 */
namespace PrismGradientLine
{
	/** The radius of an angular gradient's ring, for a box of this size. */
	double GetRingRadius(const FVector2D& Size);

	/** The point of a position along the gradient. Anchor: FPrismGradientView::LineAnchor. */
	FVector2D GetPoint(const FPrismGradientShape& Shape, const FVector2D& Size, const FVector2D& Anchor, float Position);

	/** The place along the gradient nearest to a point. Previous: where it was, so that a stop does not jump from one end of a ring to the other. */
	float GetPosition(const FPrismGradientShape& Shape, const FVector2D& Size, const FVector2D& Point, float Previous);

	/** The positions of a linear gradient's ends: its first and its last stop, or 0 and 1 when these are at one place. */
	FFloatInterval GetEnds(TConstArrayView<FPrismGradientStop> Stops);

	/**
	 * The gradient after one of its handles (not a stop, not the line) was dragged to Point.
	 * Before: the gradient when the drag began. bAngleOnly: the stops are a preset's, so an end only turns.
	 * bSnap: angles in steps of 15 degrees. Anchor is moved so that the line stays where the other end is.
	 */
	FPrismGradientEdit DragHandle(const FPrismGradientEdit& Before, EPrismGradientPart Handle, const FVector2D& Size, const FVector2D& Point,
		bool bAngleOnly, bool bSnap, FVector2D& Anchor);
}
