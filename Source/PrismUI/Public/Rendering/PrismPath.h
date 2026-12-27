#pragma once

#include "CoreMinimal.h"

/**
 * Lines along a path, drawn as anti-aliased geometry: the busy indicators' rings, outlines and bars.
 *
 * A path is a list of points in local units, open or closed, with the distance of each point along it. Builders make
 * the shapes; ExtractSubPath cuts the part a spinner shows; Stroke turns points into triangles with a soft edge one
 * device pixel wide, so the line looks the same at any scale.
 */
namespace PrismPath
{
	struct PRISMUI_API FPath
	{
		TArray<FVector2f> Points;
		/** Distance of each point from the first, along the path. */
		TArray<float> Distances;
		bool bClosed = false;
		/** Full length; for a closed path it includes the way back to the first point. */
		float Length = 0.f;

		void Reset();
		/** Drops points that repeat the one before and measures the path. Call after adding the points. */
		void Finish(bool bInClosed);
	};

	/** A closed circle starting at StartAngle (radians, 0 points right, positive turns clockwise on screen). */
	PRISMUI_API void MakeCircle(FPath& Out, FVector2f Center, float Radius, float StartAngle, float MaxSegmentLength);

	/**
	 * A closed outline through Corners (clockwise on screen) with each corner rounded by CornerRadius. A radius larger
	 * than a corner allows is reduced to fit half the shorter of its two sides. The path starts half way along the side
	 * from the last corner to the first.
	 */
	PRISMUI_API void MakeRoundedPolygon(FPath& Out, TConstArrayView<FVector2f> Corners, float CornerRadius, float MaxSegmentLength);

	/** The corners of a regular polygon of Sides sides inside a box of Size around Center: the first at the top when
	 * Rotation is 0 (degrees, clockwise), clockwise after it. A box that is not square stretches it. */
	PRISMUI_API void MakePolygonCorners(TArray<FVector2f>& Out, FVector2f Center, FVector2f Size, int32 Sides, float RotationDegrees);

	/** An open straight path. */
	PRISMUI_API void MakeLine(FPath& Out, FVector2f From, FVector2f To);

	/**
	 * The points of the part of Path from StartDistance, Length long. On a closed path the part wraps past the end; on an
	 * open one it is cut at both ends. Out is empty when nothing of it lies on the path.
	 */
	PRISMUI_API void ExtractSubPath(const FPath& Path, float StartDistance, float Length, TArray<FVector2f>& Out);

	struct PRISMUI_API FStrokeMesh
	{
		TArray<FVector2f> Positions;
		/** Coverage of each position, 0..1: 0 on the soft outer edge. */
		TArray<float> Alphas;
		TArray<uint32> Indices;

		void Reset();
		int32 NumVertices() const { return Positions.Num(); }
	};

	/**
	 * Adds a line Width wide along Points to Out. EdgeWidth is one device pixel in local units: the soft edge. Corners
	 * are mitred; open ends are flat at the end point, or round (a half disc past it) with bRoundCaps. bSoftEnds gives flat
	 * ends the same soft edge as the sides.
	 */
	PRISMUI_API void Stroke(TConstArrayView<FVector2f> Points, bool bClosed, float Width, float EdgeWidth, bool bRoundCaps, FStrokeMesh& Out, bool bSoftEnds = false);
}
