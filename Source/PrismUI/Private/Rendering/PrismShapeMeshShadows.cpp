#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMeshWriter.h"

using namespace PrismGeom;

/**
 * Shadows without materials or render targets.
 *
 * A blurred shadow is a smooth function of position, and the coverage of a gaussian-blurred rounded rect can be
 * computed directly (FBlurredRect). So the shadow is drawn as bands of triangles that follow the shape's outline,
 * with the coverage evaluated at each vertex and interpolated by the GPU in between.
 *
 * The bands start at the shape's own edge and go outward (drop shadow) or inward (inner shadow). That gives two
 * things for free: a drop shadow is never drawn under the shape, so a translucent fill is not darkened by its own
 * shadow, and an inner shadow never leaks outside it. Neither needs clipping.
 */
namespace PrismMeshBuild
{
	namespace
	{
		/** A gaussian is visually gone this many standard deviations from an edge (0.6% of its height). */
		constexpr float SigmaReach = 2.5f;

		/**
		 * Extra points on the straight edges, close to their ends. Along the middle of an edge the shadow does not
		 * change, but within Reach of a corner it does, and vertices are the only places where it is sampled.
		 */
		void SubdivideNearCorners(const FRoundedRect& Rect, float Reach, FEdgeSubdivision& OutSubdivision)
		{
			if (Reach <= 0.f)
			{
				return;
			}
			const float Steps[] = { 1.f / 3.f, 2.f / 3.f, 1.f, 1.5f };
			for (int32 Edge = 0; Edge < 4; ++Edge)
			{
				FVector2f Start, End;
				GetStraightEdge(Rect, Edge, Start, End);
				const float Length = (End - Start).Size();
				if (Length <= UE_KINDA_SMALL_NUMBER)
				{
					continue;
				}
				for (const float Step : Steps)
				{
					const float Param = Reach * Step / Length;
					if (Param < 0.5f)
					{
						OutSubdivision.AddUnique(Edge, Param);
						OutSubdivision.AddUnique(Edge, 1.f - Param);
					}
				}
				OutSubdivision.AddUnique(Edge, 0.5f);
			}
			OutSubdivision.Sort();
		}

		/**
		 * Emits NumBands bands between Start and Start grown by the given amount per side (negative shrinks).
		 * CoverageFn(Position) returns 0..1 and is evaluated at every vertex. Returns the vertex base of the first
		 * contour and its point count, so the caller can attach a fringe to it.
		 */
		template <typename CoverageFnType>
		SlateIndex AddSampledBands(FWriter& Writer, const FRoundedRect& Start, const FMargin& Growth, float CornerReach, int32 NumBands, int32 CornerSegments,
			const FEdgeSubdivision& Subdivision, const FLinearColor& Color, CoverageFnType&& CoverageFn, int32& OutNumPoints)
		{
			FContour Contour;
			const auto ColorFn = [&](int32, FVector2f Point)
			{
				return WithAlpha(Color, Color.A * FMath::Clamp(CoverageFn(Point), 0.f, 1.f));
			};

			// Growing rounds the corners (the outline of a distance), shrinking keeps sharp corners sharp.
			const bool bOutward = Growth.Left >= 0.f && Growth.Top >= 0.f && Growth.Right >= 0.f && Growth.Bottom >= 0.f;

			BuildContour(Start, CornerSegments, &Subdivision, Contour);
			const SlateIndex FirstBase = Writer.AddContour(Contour, ColorFn);
			OutNumPoints = Contour.Num();

			SlateIndex PreviousBase = FirstBase;
			for (int32 Band = 1; Band <= NumBands; ++Band)
			{
				const float Alpha = static_cast<float>(Band) / static_cast<float>(NumBands);
				const FRoundedRect Rect = bOutward
					? Start.GrowRounded(Growth.Left * Alpha, Growth.Top * Alpha, Growth.Right * Alpha, Growth.Bottom * Alpha, CornerReach * Alpha)
					: Start.Inset(-Growth.Left * Alpha, -Growth.Top * Alpha, -Growth.Right * Alpha, -Growth.Bottom * Alpha);
				BuildContour(Rect, CornerSegments, &Subdivision, Contour);
				const SlateIndex Base = Writer.AddContour(Contour, ColorFn);
				Writer.ConnectRing(PreviousBase, Base, OutNumPoints, true);
				PreviousBase = Base;
			}
			return FirstBase;
		}

		int32 ComputeNumBands(float ReachInPixels)
		{
			return FMath::Clamp(FMath::CeilToInt32(ReachInPixels / 3.f), 2, 16);
		}
	}

	void AddDropShadow(FContext& Context, const FPrismShadowLayer& Shadow)
	{
		FLinearColor Color = Shadow.Color;
		Color.A *= Context.Opacity;
		if (Color.A < MinVisibleAlpha)
		{
			return;
		}

		const FRoundedRect Caster = Context.Shape.Offset(Shadow.Spread).Translated(Shadow.Offset);
		if (Caster.IsEmpty())
		{
			return;
		}

		const bool bDrawUnderShape = Context.Desc.bShadowsBehindTransparentFill;
		const float Blur = FMath::Max(Shadow.Blur, 0.f);
		const bool bHardEdge = Blur * Context.PixelScale < 1.f;

		if (bHardEdge && (bDrawUnderShape || Context.bOpaqueFill))
		{
			// Nothing to blur and nothing to cut out: the shadow is simply the caster shape, drawn under the fill.
			AddSolidRect(Context, Caster, Color);
			return;
		}

		// A hard shadow under a translucent fill still has to be cut out, so it goes through the sampled path with the
		// smallest blur that the mesh can represent. It comes out about a pixel soft.
		const float Sigma = FMath::Max(Blur * 0.5f, 0.5f / Context.PixelScale);
		const float Reach = FMath::Max(Shadow.Spread, 0.f) + Sigma * SigmaReach;
		const FBlurredRect Blurred(Caster, Sigma);

		// How far the visible shadow extends beyond each side of the shape.
		const FMargin Growth(
			FMath::Max(0.f, Reach - Shadow.Offset.X),
			FMath::Max(0.f, Reach - Shadow.Offset.Y),
			FMath::Max(0.f, Reach + Shadow.Offset.X),
			FMath::Max(0.f, Reach + Shadow.Offset.Y));
		const float MaxGrowth = FMath::Max(FMath::Max(Growth.Left, Growth.Right), FMath::Max(Growth.Top, Growth.Bottom));

		// Start half a pixel inside the shape, under its anti-aliasing fringe, so no gap shows between the two.
		const FRoundedRect Start = Context.Shape.Offset(-Context.HalfPixel);
		const FMargin GrowthFromStart(Growth.Left + Context.HalfPixel, Growth.Top + Context.HalfPixel, Growth.Right + Context.HalfPixel, Growth.Bottom + Context.HalfPixel);

		const int32 CornerSegments = ComputeCornerSegments((Context.Shape.GetMaxRadius() + MaxGrowth) * Context.PixelScale);
		FEdgeSubdivision Subdivision;
		SubdivideNearCorners(Start, Reach + FMath::Max(FMath::Abs(Shadow.Offset.X), FMath::Abs(Shadow.Offset.Y)), Subdivision);

		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		const auto CoverageFn = [&Blurred](FVector2f Point) { return Blurred.Coverage(Point); };
		int32 NumPoints = 0;

		if (MaxGrowth > 0.f)
		{
			AddSampledBands(Writer, Start, GrowthFromStart, Reach + Context.HalfPixel, ComputeNumBands(MaxGrowth * Context.PixelScale), CornerSegments, Subdivision, Color, CoverageFn, NumPoints);
		}

		if (bDrawUnderShape)
		{
			// The part under the shape: bands from the same edge inward to the centre.
			const FVector2f HalfSize = Start.GetSize() * 0.5f;
			const FMargin Inward(-HalfSize.X, -HalfSize.Y, -HalfSize.X, -HalfSize.Y);
			AddSampledBands(Writer, Start, Inward, 0.f, ComputeNumBands(FMath::Min(HalfSize.X, HalfSize.Y) * Context.PixelScale), CornerSegments, Subdivision, Color, CoverageFn, NumPoints);
		}
	}

	void AddInnerShadow(FContext& Context, const FPrismShadowLayer& Shadow)
	{
		FLinearColor Color = Shadow.Color;
		Color.A *= Context.Opacity;
		if (Color.A < MinVisibleAlpha)
		{
			return;
		}

		// An inner shadow is what is left of the shape after a blurred, shrunk and shifted copy of it is cut out.
		const float Spread = FMath::Max(Shadow.Spread, 0.f);
		const FRoundedRect Hole = Context.Shape.Offset(-Spread).Translated(Shadow.Offset);
		if (Shadow.Blur * Context.PixelScale < 1.f)
		{
			AddHardInnerShadow(Context, Hole, Color);
			return;
		}
		const float Sigma = FMath::Max(FMath::Max(Shadow.Blur, 0.f) * 0.5f, 0.5f / Context.PixelScale);
		const float Reach = Spread + Sigma * SigmaReach;
		const FBlurredRect Blurred(Hole, Sigma);
		const bool bHoleIsEmpty = Hole.IsEmpty();

		// How deep the shadow reaches in from each side of the shape.
		const FVector2f HalfSize = Context.Size * 0.5f;
		const FMargin Depth(
			FMath::Clamp(Reach + Shadow.Offset.X, 0.f, HalfSize.X),
			FMath::Clamp(Reach + Shadow.Offset.Y, 0.f, HalfSize.Y),
			FMath::Clamp(Reach - Shadow.Offset.X, 0.f, HalfSize.X),
			FMath::Clamp(Reach - Shadow.Offset.Y, 0.f, HalfSize.Y));
		const float MaxDepth = FMath::Max(FMath::Max(Depth.Left, Depth.Right), FMath::Max(Depth.Top, Depth.Bottom));
		if (MaxDepth <= 0.f)
		{
			return;
		}

		const FRoundedRect Start = Context.Shape.Offset(-Context.HalfPixel);
		const FMargin Inward(-Depth.Left, -Depth.Top, -Depth.Right, -Depth.Bottom);
		const int32 CornerSegments = ComputeCornerSegments(Context.Shape.GetMaxRadius() * Context.PixelScale);
		FEdgeSubdivision Subdivision;
		SubdivideNearCorners(Start, Reach + FMath::Max(FMath::Abs(Shadow.Offset.X), FMath::Abs(Shadow.Offset.Y)), Subdivision);

		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		const auto CoverageFn = [&Blurred, bHoleIsEmpty](FVector2f Point) { return bHoleIsEmpty ? 1.f : 1.f - Blurred.Coverage(Point); };
		int32 NumPoints = 0;
		const SlateIndex EdgeBase = AddSampledBands(Writer, Start, Inward, 0.f, ComputeNumBands(MaxDepth * Context.PixelScale), CornerSegments, Subdivision, Color, CoverageFn, NumPoints);

		// Anti-aliasing fringe along the shape edge: same colours as the edge vertices, alpha falling to zero.
		FContour Fringe;
		BuildContour(Context.Shape.Offset(Context.HalfPixel), CornerSegments, &Subdivision, Fringe);
		const SlateIndex FringeBase = Writer.AddContour(Fringe, [&](int32 Index, FVector2f)
		{
			return WithAlpha(Writer.Section.Vertices[EdgeBase + Index].Color, 0.f);
		});
		Writer.ConnectRing(EdgeBase, FringeBase, NumPoints, true);
	}
}
