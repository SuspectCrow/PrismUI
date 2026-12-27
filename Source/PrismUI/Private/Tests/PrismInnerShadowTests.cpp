#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMesh.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismInnerShadowTestsPrivate
{
	using namespace PrismGeom;

	const FVector2f Size(100.f, 60.f);
	const FVector4f Radii(18.f, 18.f, 18.f, 6.f);

	struct FOutline
	{
		explicit FOutline(const FRoundedRect& Rect)
		{
			BuildContour(Rect, 48, nullptr, Contour);
		}

		/** Distance to the edge, negative inside. */
		float SignedDistance(FVector2f Point) const
		{
			float Best = UE_BIG_NUMBER;
			bool bInside = true;
			for (int32 Index = 0; Index < Contour.Num(); ++Index)
			{
				const FVector2f Start = Contour.Points[Index];
				const FVector2f Along = Contour.Points[(Index + 1) % Contour.Num()] - Start;
				if (Along.SizeSquared() <= UE_SMALL_NUMBER)
				{
					continue;
				}
				bInside &= FVector2f::CrossProduct(Along, Point - Start) >= 0.f;
				const float Share = FMath::Clamp(FVector2f::DotProduct(Point - Start, Along) / Along.SizeSquared(), 0.f, 1.f);
				Best = FMath::Min(Best, (Point - Start - Along * Share).Size());
			}
			return bInside ? -Best : Best;
		}

		FContour Contour;
	};

	/** The alpha of every triangle over a point, added up: more than the shadow's own means that parts overlap. */
	float AlphaAt(const FPrismShapeMesh& Mesh, FVector2f Point)
	{
		float Alpha = 0.f;
		for (const FPrismMeshSection& Section : Mesh.GetSections())
		{
			for (int32 Index = 0; Index + 2 < Section.Indices.Num(); Index += 3)
			{
				const FPrismMeshVertex& A = Section.Vertices[Section.Indices[Index]];
				const FPrismMeshVertex& B = Section.Vertices[Section.Indices[Index + 1]];
				const FPrismMeshVertex& C = Section.Vertices[Section.Indices[Index + 2]];
				const float Area = FVector2f::CrossProduct(B.Position - A.Position, C.Position - A.Position);
				if (FMath::Abs(Area) <= UE_KINDA_SMALL_NUMBER)
				{
					continue;
				}
				const float ShareA = FVector2f::CrossProduct(B.Position - Point, C.Position - Point) / Area;
				const float ShareB = FVector2f::CrossProduct(C.Position - Point, A.Position - Point) / Area;
				const float ShareC = 1.f - ShareA - ShareB;
				if (ShareA >= 0.f && ShareB >= 0.f && ShareC >= 0.f)
				{
					Alpha += ShareA * A.Color.A + ShareB * B.Color.A + ShareC * C.Color.A;
				}
			}
		}
		return Alpha;
	}

	FPrismShapeMesh BuildShadow(EPrismCornerShape CornerShape, float Smoothing, FVector2f Offset, float Spread)
	{
		FPrismShapeDesc Desc;
		Desc.CornerRadii = Radii;
		Desc.bCutCorners = CornerShape == EPrismCornerShape::Cut;
		Desc.CornerSmoothing = Smoothing;
		FPrismShadowLayer& Shadow = Desc.Shadows.AddDefaulted_GetRef();
		Shadow.bInner = true;
		Shadow.Offset = Offset;
		Shadow.Spread = Spread;
		Shadow.Blur = 0.f;
		Shadow.Color = FLinearColor::Red;
		FPrismShapeBuildParams Params;
		Params.Size = Size;
		FPrismShapeMesh Mesh;
		FPrismShapeMeshBuilder::Build(Desc, Params, Mesh);
		return Mesh;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismHardInnerShadowTest, "PrismUI.Rendering.Mesh.HardInnerShadow", PrismTests::Flags)
bool FPrismHardInnerShadowTest::RunTest(const FString& Parameters)
{
	using namespace PrismInnerShadowTestsPrivate;

	struct FCorners
	{
		const TCHAR* Name;
		EPrismCornerShape Shape;
		float Smoothing;
	};
	const FCorners AllCorners[] = { { TEXT("Round"), EPrismCornerShape::Round, 0.f }, { TEXT("Smooth 0.6"), EPrismCornerShape::Smooth, 0.6f },
		{ TEXT("Smooth 1"), EPrismCornerShape::Smooth, 1.f }, { TEXT("Cut"), EPrismCornerShape::Cut, 0.f } };
	struct FPlace
	{
		FVector2f Offset;
		float Spread;
	};
	const FPlace Places[] = { { FVector2f(0.f, 0.f), 6.f }, { FVector2f(8.f, 8.f), 0.f }, { FVector2f(0.f, 5.f), 0.f }, { FVector2f(-7.f, 3.f), 2.f }, { FVector2f(40.f, -20.f), 0.f } };

	for (const FCorners& Corners : AllCorners)
	{
		const FRoundedRect Shape = FRoundedRect::Make(Size, Radii, FCornerStyle{ Corners.Shape == EPrismCornerShape::Cut, Corners.Smoothing });
		const FOutline ShapeOutline(Shape);
		for (const FPlace& Place : Places)
		{
			const FOutline HoleOutline(Shape.Offset(-Place.Spread).Translated(Place.Offset));
			const FPrismShapeMesh Mesh = BuildShadow(Corners.Shape, Corners.Smoothing, Place.Offset, Place.Spread);
			int32 NumWrong = 0;
			FVector2f FirstWrong = FVector2f::ZeroVector;
			// Steps that do not land on the mesh's edges. Within a pixel of an outline the shadow fades from one side to the other.
			for (float Y = -1.53f; Y < Size.Y + 2.f; Y += 0.917f)
			{
				for (float X = -1.47f; X < Size.X + 2.f; X += 0.913f)
				{
					const FVector2f Point(X, Y);
					const float ToShape = ShapeOutline.SignedDistance(Point);
					const float ToHole = HoleOutline.SignedDistance(Point);
					if (FMath::Abs(ToShape) < 0.8f || FMath::Abs(ToHole) < 0.8f)
					{
						continue;
					}
					const float Expected = ToShape < 0.f && ToHole > 0.f ? 1.f : 0.f;
					if (!FMath::IsNearlyEqual(AlphaAt(Mesh, Point), Expected, 0.02f) && NumWrong++ == 0)
					{
						FirstWrong = Point;
					}
				}
			}
			TestEqual(FString::Printf(TEXT("%s, offset %s, spread %.0f: wrong places, the first at %s"), Corners.Name, *Place.Offset.ToString(), Place.Spread, *FirstWrong.ToString()), NumWrong, 0);
		}

		const FVector2f Middle(51.3f, 31.7f);
		TestFalse(FString::Printf(TEXT("%s: without an offset or a spread there is nothing to see"), Corners.Name),
			BuildShadow(Corners.Shape, Corners.Smoothing, FVector2f::ZeroVector, 0.f).ComputeVisibleBounds().bIsValid);
		TestEqual(FString::Printf(TEXT("%s: a hole that has left the shape leaves all of it"), Corners.Name),
			AlphaAt(BuildShadow(Corners.Shape, Corners.Smoothing, FVector2f(150.f, 0.f), 0.f), Middle), 1.f, 0.02f);
		TestEqual(FString::Printf(TEXT("%s: so does a spread that closes the hole"), Corners.Name),
			AlphaAt(BuildShadow(Corners.Shape, Corners.Smoothing, FVector2f::ZeroVector, 40.f), Middle), 1.f, 0.02f);
	}
	return true;
}

#endif
