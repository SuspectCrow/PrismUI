#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMeshWriter.h"

using namespace PrismGeom;

/**
 * An inner shadow without blur: the part of the shape that its hole leaves, with both edges anti-aliased.
 *
 * Both outlines are convex and share a point inside, so the part between them is a ring around that point. A ray toward
 * every corner of either outline, and toward every place where the two cross, gives the ring exactly. The bands of the
 * blurred shadow cannot: they follow the shape's outline, and the hole's edge runs across them.
 */
namespace PrismMeshBuild
{
	namespace
	{
		/** Outlines closer than this count as touching. */
		constexpr float TouchDistance = 0.001f;

		float Cross(FVector2f A, FVector2f B)
		{
			return A.X * B.Y - A.Y * B.X;
		}

		bool IsInside(const FContour& Contour, FVector2f Point)
		{
			for (int32 Index = 0; Index < Contour.Num(); ++Index)
			{
				const FVector2f Start = Contour.Points[Index];
				const FVector2f Edge = Contour.Points[(Index + 1) % Contour.Num()] - Start;
				if (Edge.SizeSquared() > UE_KINDA_SMALL_NUMBER * UE_KINDA_SMALL_NUMBER && Cross(Edge, Point - Start) <= 0.f)
				{
					return false;
				}
			}
			return true;
		}

		/** How far an outline is from a point inside it. Asked in clockwise order, a whole turn walks the outline once. */
		struct FRayCaster
		{
			FRayCaster(const FContour& InContour, FVector2f InOrigin)
				: Contour(InContour)
				, Origin(InOrigin)
			{
			}

			float Cast(FVector2f Direction)
			{
				for (int32 Step = 0; Step < Contour.Num(); ++Step)
				{
					const FVector2f Start = Contour.Points[Current] - Origin;
					const FVector2f End = Contour.Points[(Current + 1) % Contour.Num()] - Origin;
					const float Turn = Cross(Direction, End - Start);
					if (Turn > UE_SMALL_NUMBER && Cross(Start, Direction) >= 0.f && Cross(Direction, End) >= 0.f)
					{
						Last = Cross(Start, End - Start) / Turn;
						return Last;
					}
					Current = (Current + 1) % Contour.Num();
				}
				// Rounding can put a ray between two edges, at the point where they meet.
				return Last;
			}

		private:
			const FContour& Contour;
			FVector2f Origin;
			int32 Current = 0;
			float Last = 0.f;
		};

		struct FRay
		{
			float Angle = 0.f;
			FVector2f Direction = FVector2f::ZeroVector;
			/** The shape's edge and the hole's, half a pixel inside and outside of each. */
			float ShapeIn = 0.f;
			float ShapeOut = 0.f;
			float HoleIn = 0.f;
			float HoleOut = 0.f;
		};
		typedef TArray<FRay, TInlineAllocator<416>> FRays;

		/** Between two rays, where the shape's edge and one of the hole's cross. */
		void AddCrossing(const FRay& A, const FRay& B, float FRay::* HoleEdge, FRays& OutRays)
		{
			const float GapA = A.ShapeIn - A.*HoleEdge;
			const float GapB = B.ShapeIn - B.*HoleEdge;
			if (FMath::Min(GapA, GapB) > -TouchDistance || FMath::Max(GapA, GapB) < TouchDistance)
			{
				return;
			}
			const FVector2f ShapeStart = A.Direction * A.ShapeIn;
			const FVector2f ShapeStep = B.Direction * B.ShapeIn - ShapeStart;
			const FVector2f HoleStart = A.Direction * (A.*HoleEdge);
			const FVector2f HoleStep = B.Direction * (B.*HoleEdge) - HoleStart;
			const float Turn = Cross(ShapeStep, HoleStep);
			if (FMath::Abs(Turn) > UE_SMALL_NUMBER)
			{
				const FVector2f Point = ShapeStart + ShapeStep * FMath::Clamp(Cross(HoleStart - ShapeStart, HoleStep) / Turn, 0.f, 1.f);
				OutRays.AddDefaulted_GetRef().Angle = FMath::Atan2(Point.Y, Point.X);
			}
		}
	}

	void AddHardInnerShadow(FContext& Context, const FRoundedRect& Hole, const FLinearColor& Color)
	{
		const float Half = Context.HalfPixel;
		const FRoundedRect HoleInRect = Hole.Offset(-Half);
		const FRoundedRect ShapeInRect = Context.Shape.Offset(-Half);
		if (HoleInRect.IsEmpty() || ShapeInRect.IsEmpty())
		{
			AddSolidRect(Context, Context.Shape, Color);
			return;
		}
		const int32 CornerSegments = ComputeCornerSegments((FMath::Max(Context.Shape.GetMaxRadius(), Hole.GetMaxRadius()) + Half) * Context.PixelScale);
		FContour ShapeIn, ShapeOut, HoleIn, HoleOut;
		BuildContour(ShapeInRect, CornerSegments, nullptr, ShapeIn);
		BuildContour(Context.Shape.Offset(Half), CornerSegments, nullptr, ShapeOut);
		BuildContour(HoleInRect, CornerSegments, nullptr, HoleIn);
		BuildContour(Hole.Offset(Half), CornerSegments, nullptr, HoleOut);

		// Between the two centres: inside both whenever a shape and its moved copy overlap at all. If not, all of it is shadow.
		const FVector2f Origin = (Context.Shape.GetCenter() + Hole.GetCenter()) * 0.5f;
		if (!IsInside(ShapeIn, Origin) || !IsInside(HoleIn, Origin))
		{
			AddSolidRect(Context, Context.Shape, Color);
			return;
		}

		FRays Rays;
		for (const FContour* Contour : { &ShapeIn, &HoleIn, &HoleOut })
		{
			for (const FVector2f& Point : Contour->Points)
			{
				Rays.AddDefaulted_GetRef().Angle = FMath::Atan2(Point.Y - Origin.Y, Point.X - Origin.X);
			}
		}
		const auto CastAll = [&]
		{
			Rays.Sort([](const FRay& A, const FRay& B) { return A.Angle < B.Angle; });
			FRayCaster ToShapeIn(ShapeIn, Origin), ToShapeOut(ShapeOut, Origin), ToHoleIn(HoleIn, Origin), ToHoleOut(HoleOut, Origin);
			for (FRay& Ray : Rays)
			{
				FMath::SinCos(&Ray.Direction.Y, &Ray.Direction.X, Ray.Angle);
				Ray.ShapeIn = ToShapeIn.Cast(Ray.Direction);
				Ray.ShapeOut = ToShapeOut.Cast(Ray.Direction);
				Ray.HoleIn = ToHoleIn.Cast(Ray.Direction);
				Ray.HoleOut = ToHoleOut.Cast(Ray.Direction);
			}
		};
		CastAll();
		FRays Crossings;
		for (int32 Index = 0; Index < Rays.Num(); ++Index)
		{
			const FRay& Next = Rays[(Index + 1) % Rays.Num()];
			AddCrossing(Rays[Index], Next, &FRay::HoleIn, Crossings);
			AddCrossing(Rays[Index], Next, &FRay::HoleOut, Crossings);
		}
		if (Crossings.Num() > 0)
		{
			Rays.Append(Crossings);
			CastAll();
		}

		// Where the hole comes to the shape's edge the shadow gets thinner than a pixel and fades out.
		const auto Strength = [](const FRay& Ray)
		{
			return FMath::Clamp((Ray.ShapeIn - Ray.HoleIn) / FMath::Max(Ray.HoleOut - Ray.HoleIn, UE_KINDA_SMALL_NUMBER), 0.f, 1.f);
		};
		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		const auto AddRing = [&](TFunctionRef<float(const FRay&)> Distance, bool bClear)
		{
			const SlateIndex Base = static_cast<SlateIndex>(Writer.Section.Vertices.Num());
			for (const FRay& Ray : Rays)
			{
				Writer.AddVertex(Origin + Ray.Direction * Distance(Ray), WithAlpha(Color, bClear ? 0.f : Color.A * Strength(Ray)));
			}
			return Base;
		};
		const SlateIndex Outer = AddRing([](const FRay& Ray) { return Ray.ShapeOut; }, true);
		const SlateIndex Edge = AddRing([](const FRay& Ray) { return Ray.ShapeIn; }, false);
		const SlateIndex Inner = AddRing([](const FRay& Ray) { return FMath::Min(Ray.ShapeIn, Ray.HoleOut); }, false);
		const SlateIndex Clear = AddRing([](const FRay& Ray) { return FMath::Min(Ray.ShapeIn, Ray.HoleIn); }, true);
		Writer.ConnectRing(Outer, Edge, Rays.Num(), true);
		Writer.ConnectRing(Edge, Inner, Rays.Num(), true);
		Writer.ConnectRing(Inner, Clear, Rays.Num(), true);
	}
}
