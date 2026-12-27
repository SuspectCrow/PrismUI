#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMesh.h"

/** Shared state and vertex helpers of the shape mesh builder. Private to the module. */
namespace PrismMeshBuild
{
	/** Alpha below this is not worth a triangle: it rounds to zero in an 8-bit target. */
	inline constexpr float MinVisibleAlpha = 1.f / 512.f;
	/** Two points of an outline closer than this are one. */
	inline constexpr float SamePoint = 1.e-3f;

	struct FContext
	{
		const FPrismShapeDesc& Desc;
		FPrismShapeMesh& Mesh;
		FVector2f Size;
		/** Device pixels per Slate unit. */
		float PixelScale;
		/** Half a device pixel in Slate units: the anti-aliasing fringe reaches this far on each side of an edge. */
		float HalfPixel;
		PrismGeom::FRoundedRect Shape;
		float Opacity;
		bool bOpaqueFill;
	};

	/** Appends vertices and triangles to one mesh section. */
	struct FWriter
	{
		explicit FWriter(FPrismMeshSection& InSection)
			: Section(InSection)
		{
		}

		SlateIndex AddVertex(FVector2f Position, const FLinearColor& Color, FVector2f UV = FVector2f::ZeroVector)
		{
			const int32 Index = Section.Vertices.Num();
			Section.Vertices.Add(FPrismMeshVertex{ Position, UV, Color });
			return static_cast<SlateIndex>(Index);
		}

		void AddTriangle(SlateIndex A, SlateIndex B, SlateIndex C)
		{
			Section.Indices.Add(A);
			Section.Indices.Add(B);
			Section.Indices.Add(C);
		}

		/** Adds one vertex per contour point. ColorFn(PointIndex, Position) returns the vertex colour. */
		template <typename ColorFnType>
		SlateIndex AddContour(const PrismGeom::FContour& Contour, ColorFnType&& ColorFn)
		{
			const SlateIndex Base = static_cast<SlateIndex>(Section.Vertices.Num());
			Section.Vertices.Reserve(Section.Vertices.Num() + Contour.Num());
			for (int32 Index = 0; Index < Contour.Num(); ++Index)
			{
				AddVertex(Contour.Points[Index], ColorFn(Index, Contour.Points[Index]));
			}
			return Base;
		}

		/** Stitches two contours of the same point count into a band of quads. */
		void ConnectRing(SlateIndex BaseA, SlateIndex BaseB, int32 NumPoints, bool bSkipTransparent)
		{
			Section.Indices.Reserve(Section.Indices.Num() + NumPoints * 6);
			for (int32 Index = 0; Index < NumPoints; ++Index)
			{
				const int32 Next = (Index + 1) % NumPoints;
				const SlateIndex A0 = BaseA + Index;
				const SlateIndex A1 = BaseA + Next;
				const SlateIndex B0 = BaseB + Index;
				const SlateIndex B1 = BaseB + Next;
				if (bSkipTransparent
					&& Section.Vertices[A0].Color.A < MinVisibleAlpha && Section.Vertices[A1].Color.A < MinVisibleAlpha
					&& Section.Vertices[B0].Color.A < MinVisibleAlpha && Section.Vertices[B1].Color.A < MinVisibleAlpha)
				{
					continue;
				}
				AddTriangle(A0, A1, B1);
				AddTriangle(A0, B1, B0);
			}
		}

		/** Fills a contour with a fan around a centre vertex. */
		void ConnectFan(SlateIndex Center, SlateIndex Base, int32 NumPoints)
		{
			Section.Indices.Reserve(Section.Indices.Num() + NumPoints * 3);
			for (int32 Index = 0; Index < NumPoints; ++Index)
			{
				AddTriangle(Center, Base + Index, Base + (Index + 1) % NumPoints);
			}
		}

		/** Adds a convex polygon as a fan. VertexFn(Position, OutColor, OutUV) fills in each vertex. */
		template <typename VertexFnType>
		void AddConvexPolygon(const PrismGeom::FPolygon& Polygon, VertexFnType&& VertexFn)
		{
			const int32 NumPoints = Polygon.Num();
			if (NumPoints < 3)
			{
				return;
			}
			const SlateIndex Base = static_cast<SlateIndex>(Section.Vertices.Num());
			for (const FVector2f& Point : Polygon)
			{
				FLinearColor Color;
				FVector2f UV = FVector2f::ZeroVector;
				VertexFn(Point, Color, UV);
				AddVertex(Point, Color, UV);
			}
			for (int32 Index = 1; Index + 1 < NumPoints; ++Index)
			{
				AddTriangle(Base, Base + Index, Base + Index + 1);
			}
		}

		FPrismMeshSection& Section;
	};

	inline FLinearColor WithAlpha(const FLinearColor& Color, float Alpha)
	{
		return FLinearColor(Color.R, Color.G, Color.B, Alpha);
	}

	/** Draws a rounded rect in one colour with an anti-aliased edge. Used by solid fills and hard shadows. */
	void AddSolidRect(FContext& Context, const PrismGeom::FRoundedRect& Rect, const FLinearColor& Color);

	/** Extra points on the straight edges, close enough for a stroke's colours to follow its gradient. */
	void SubdivideForGradient(const FContext& Context, const PrismGeom::FRoundedRect& Rect, PrismGeom::FEdgeSubdivision& OutSubdivision);

	void AddStroke(FContext& Context, const FPrismStrokeLayer& Stroke);

	/**
	 * Defined in PrismShapeMeshOpenStroke.cpp. For a stroke with sides of no width between sides that have one.
	 * OuterShare is how much of a width lies outside the shape's edge.
	 */
	void AddOpenStroke(FContext& Context, const FPrismStrokeLayer& Stroke, const FMargin& SideWidths, float OuterShare);

	/** Defined in PrismShapeMeshDashes.cpp. For a stroke whose IsDashed is true. */
	void AddDashedStroke(FContext& Context, const FPrismStrokeLayer& Stroke);

	/** Defined in PrismShapeMeshNineSlice.cpp. For an image with a known size. */
	void AddNineSliceFill(FContext& Context, const FPrismPaint& Paint, FVector2f ImageSize, const FLinearColor& Tint);

	/** Defined in PrismShapeMeshShadows.cpp. */
	void AddDropShadow(FContext& Context, const FPrismShadowLayer& Shadow);
	void AddInnerShadow(FContext& Context, const FPrismShadowLayer& Shadow);

	/** Defined in PrismShapeMeshHardInnerShadow.cpp. The shape less Hole, with sharp edges. */
	void AddHardInnerShadow(FContext& Context, const PrismGeom::FRoundedRect& Hole, const FLinearColor& Color);
}
