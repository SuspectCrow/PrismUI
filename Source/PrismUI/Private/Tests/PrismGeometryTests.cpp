#include "Rendering/PrismShapeGeometry.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismGeometryTestsPrivate
{
	float PolygonArea(const PrismGeom::FPolygon& Polygon)
	{
		float Twice = 0.f;
		for (int32 Index = 0; Index < Polygon.Num(); ++Index)
		{
			const FVector2f& A = Polygon[Index];
			const FVector2f& B = Polygon[(Index + 1) % Polygon.Num()];
			Twice += A.X * B.Y - A.Y * B.X;
		}
		return FMath::Abs(Twice) * 0.5f;
	}

	/** True when the contour never turns the wrong way (convex) and stays inside the rect's bounds. */
	bool IsConvexAndInside(const PrismGeom::FContour& Contour, const PrismGeom::FRoundedRect& Rect)
	{
		const int32 Num = Contour.Num();
		for (int32 Index = 0; Index < Num; ++Index)
		{
			const FVector2f& A = Contour.Points[Index];
			const FVector2f& B = Contour.Points[(Index + 1) % Num];
			const FVector2f& C = Contour.Points[(Index + 2) % Num];
			const float Cross = (B.X - A.X) * (C.Y - B.Y) - (B.Y - A.Y) * (C.X - B.X);
			if (Cross < -1.e-3f)
			{
				return false;
			}
			if (A.X < Rect.Min.X - 1.e-3f || A.X > Rect.Max.X + 1.e-3f || A.Y < Rect.Min.Y - 1.e-3f || A.Y > Rect.Max.Y + 1.e-3f)
			{
				return false;
			}
		}
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRoundedRectTest, "PrismUI.Rendering.Geometry.RoundedRect", PrismTests::Flags)
bool FPrismRoundedRectTest::RunTest(const FString& Parameters)
{
	using namespace PrismGeom;

	// Radii that do not fit are scaled down together: a "pill" radius becomes half the short side.
	const FRoundedRect Pill = FRoundedRect::Make(FVector2f(100.f, 40.f), FVector4f(9999.f, 9999.f, 9999.f, 9999.f));
	TestEqual(TEXT("Pill radius is half the height"), Pill.Radii[0].X, 20.f, 0.01f);
	TestEqual(TEXT("Pill max radius"), Pill.GetMaxRadius(), 20.f, 0.01f);

	const FRoundedRect Rounded = FRoundedRect::Make(FVector2f(100.f, 40.f), FVector4f(8.f, 8.f, 8.f, 8.f));
	TestEqual(TEXT("Inset reduces the radius"), Rounded.Offset(-5.f).Radii[0].X, 3.f, 0.001f);
	TestEqual(TEXT("Inset past the radius gives a sharp corner"), Rounded.Offset(-10.f).Radii[0].X, 0.f, 0.001f);
	TestEqual(TEXT("Outset grows the radius"), Rounded.Offset(4.f).Radii[0].X, 12.f, 0.001f);
	TestEqual(TEXT("Outset moves the edge"), Rounded.Offset(4.f).Min.X, -4.f, 0.001f);

	const FRoundedRect Sharp = FRoundedRect::Make(FVector2f(100.f, 40.f), FVector4f(0.f, 0.f, 0.f, 0.f));
	TestEqual(TEXT("A sharp corner stays sharp when the shape grows"), Sharp.Offset(4.f).Radii[0].X, 0.f, 0.001f);
	TestEqual(TEXT("GrowRounded rounds a sharp corner"), Sharp.GrowRounded(4.f, 4.f, 4.f, 4.f, 4.f).Radii[0].X, 4.f, 0.001f);

	TestEqual(TEXT("Distance at the centre"), Sharp.SignedDistance(FVector2f(50.f, 20.f)), -20.f, 0.001f);
	TestEqual(TEXT("Distance outside the left edge"), Sharp.SignedDistance(FVector2f(-3.f, 20.f)), 3.f, 0.001f);
	TestTrue(TEXT("A rounded corner's tip is outside the shape"), Rounded.SignedDistance(FVector2f(0.5f, 0.5f)) > 0.f);
	TestTrue(TEXT("The same point is inside the sharp shape"), Sharp.SignedDistance(FVector2f(0.5f, 0.5f)) < 0.f);

	// An inset larger than the shape collapses it instead of turning it inside out.
	TestTrue(TEXT("Over-inset is empty"), Sharp.Offset(-30.f).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismContourTest, "PrismUI.Rendering.Geometry.Contour", PrismTests::Flags)
bool FPrismContourTest::RunTest(const FString& Parameters)
{
	using namespace PrismGeom;
	using namespace PrismGeometryTestsPrivate;

	const FRoundedRect Rounded = FRoundedRect::Make(FVector2f(100.f, 40.f), FVector4f(8.f, 0.f, 16.f, 4.f));
	FContour Contour;
	BuildContour(Rounded, 4, nullptr, Contour);
	TestEqual(TEXT("Point count without subdivision"), Contour.Num(), 20);
	TestEqual(TEXT("One side per point"), Contour.Sides.Num(), Contour.Points.Num());
	TestTrue(TEXT("Contour is convex and inside the rect"), IsConvexAndInside(Contour, Rounded));

	FEdgeSubdivision Subdivision;
	Subdivision.AddUnique(0, 0.5f);
	Subdivision.AddUnique(2, 0.25f);
	Subdivision.AddUnique(2, 0.2501f); // a duplicate within tolerance
	Subdivision.AddUnique(1, 0.f);     // on a corner: ignored
	Subdivision.Sort();
	TestEqual(TEXT("Subdivision drops duplicates and end points"), Subdivision.Num(), 2);

	FContour Subdivided;
	BuildContour(Rounded, 4, &Subdivision, Subdivided);
	TestEqual(TEXT("Point count with subdivision"), Subdivided.Num(), 22);
	TestTrue(TEXT("Subdivided contour is convex and inside the rect"), IsConvexAndInside(Subdivided, Rounded));

	// Rings are stitched point by point, so an offset contour must have the same count.
	FContour Offset;
	BuildContour(Rounded.Offset(0.5f), 4, &Subdivision, Offset);
	TestEqual(TEXT("Offset contour matches point for point"), Offset.Num(), Subdivided.Num());

	TestEqual(TEXT("Sharp corners need one segment"), ComputeCornerSegments(0.f), 1);
	TestTrue(TEXT("Bigger radii get more segments"), ComputeCornerSegments(64.f) > ComputeCornerSegments(4.f));
	TestTrue(TEXT("Segments are capped"), ComputeCornerSegments(100000.f) <= 32);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismClipPolygonTest, "PrismUI.Rendering.Geometry.ClipPolygon", PrismTests::Flags)
bool FPrismClipPolygonTest::RunTest(const FString& Parameters)
{
	using namespace PrismGeom;
	using namespace PrismGeometryTestsPrivate;

	FPolygon Square;
	Square.Add(FVector2f(0.f, 0.f));
	Square.Add(FVector2f(10.f, 0.f));
	Square.Add(FVector2f(10.f, 10.f));
	Square.Add(FVector2f(0.f, 10.f));

	FPolygon Half;
	ClipPolygon(Square, FVector2f(1.f, 0.f), 5.f, Half);
	TestEqual(TEXT("Half of the square"), PolygonArea(Half), 50.f, 0.001f);

	FPolygon Quarter;
	ClipPolygon(Half, FVector2f(0.f, -1.f), -5.f, Quarter);
	TestEqual(TEXT("Quarter of the square"), PolygonArea(Quarter), 25.f, 0.001f);

	FPolygon Nothing;
	ClipPolygon(Square, FVector2f(1.f, 0.f), 20.f, Nothing);
	TestEqual(TEXT("Fully clipped polygon is empty"), Nothing.Num(), 0);

	FPolygon Everything;
	ClipPolygon(Square, FVector2f(1.f, 0.f), -20.f, Everything);
	TestEqual(TEXT("Unclipped polygon keeps its area"), PolygonArea(Everything), 100.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBlurredRectTest, "PrismUI.Rendering.Geometry.BlurredRect", PrismTests::Flags)
bool FPrismBlurredRectTest::RunTest(const FString& Parameters)
{
	using namespace PrismGeom;

	TestEqual(TEXT("Erf(0)"), Erf(0.f), 0.f, 1.e-5f);
	TestEqual(TEXT("Erf(0.5)"), Erf(0.5f), 0.5204999f, 1.e-5f);
	TestEqual(TEXT("Erf(1)"), Erf(1.f), 0.8427008f, 1.e-5f);
	TestEqual(TEXT("Erf is odd"), Erf(-1.f), -0.8427008f, 1.e-5f);
	TestEqual(TEXT("Half of a gaussian lies below its mean"), GaussianCdf(0.f), 0.5f, 1.e-5f);

	const FRoundedRect Sharp = FRoundedRect::Make(FVector2f(100.f, 100.f), FVector4f(0.f, 0.f, 0.f, 0.f));
	const FBlurredRect BlurredSharp(Sharp, 4.f);
	TestEqual(TEXT("Sharp: full coverage at the centre"), BlurredSharp.Coverage(FVector2f(50.f, 50.f)), 1.f, 0.001f);
	TestEqual(TEXT("Sharp: half coverage on an edge"), BlurredSharp.Coverage(FVector2f(0.f, 50.f)), 0.5f, 0.001f);
	TestEqual(TEXT("Sharp: a quarter on a corner"), BlurredSharp.Coverage(FVector2f(0.f, 0.f)), 0.25f, 0.001f);
	TestEqual(TEXT("Sharp: nothing far away"), BlurredSharp.Coverage(FVector2f(-20.f, 50.f)), 0.f, 0.001f);

	const FRoundedRect Rounded = FRoundedRect::Make(FVector2f(100.f, 100.f), FVector4f(10.f, 10.f, 10.f, 10.f));
	const FBlurredRect BlurredRounded(Rounded, 4.f);
	TestEqual(TEXT("Rounded: full coverage at the centre"), BlurredRounded.Coverage(FVector2f(50.f, 50.f)), 1.f, 0.001f);
	TestEqual(TEXT("Rounded: half coverage on an edge"), BlurredRounded.Coverage(FVector2f(0.f, 50.f)), 0.5f, 0.001f);
	TestTrue(TEXT("Rounded: less than a sharp corner at the corner"), BlurredRounded.Coverage(FVector2f(0.f, 0.f)) < 0.25f);

	// A shape much smaller than the blur must not come out as dark as a big one.
	const FRoundedRect Tiny = FRoundedRect::Make(FVector2f(4.f, 4.f), FVector4f(2.f, 2.f, 2.f, 2.f));
	const FBlurredRect BlurredTiny(Tiny, 8.f);
	TestTrue(TEXT("Tiny shape under a big blur is faint"), BlurredTiny.Coverage(FVector2f(2.f, 2.f)) < 0.1f);
	return true;
}

#endif
