#include "Rendering/PrismPath.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismPathTestsPrivate
{
	bool PointIs(const FVector2f& Point, float X, float Y, float Tolerance = 0.001f)
	{
		return FMath::IsNearlyEqual(Point.X, X, Tolerance) && FMath::IsNearlyEqual(Point.Y, Y, Tolerance);
	}

	PrismPath::FPath MakeSquare()
	{
		// Clockwise on screen (y down).
		PrismPath::FPath Square;
		Square.Points = { FVector2f(0.f, 0.f), FVector2f(10.f, 0.f), FVector2f(10.f, 10.f), FVector2f(0.f, 10.f) };
		Square.Finish(true);
		return Square;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPathShapesTest, "PrismUI.Rendering.PathShapes", PrismTests::Flags)
bool FPrismPathShapesTest::RunTest(const FString& Parameters)
{
	using namespace PrismPathTestsPrivate;

	PrismPath::FPath Line;
	PrismPath::MakeLine(Line, FVector2f(0.f, 0.f), FVector2f(10.f, 0.f));
	TestTrue(TEXT("Line: open, 10 long"), !Line.bClosed && FMath::IsNearlyEqual(Line.Length, 10.f));

	const PrismPath::FPath Square = MakeSquare();
	TestTrue(TEXT("Square: closed, the way back counts"), Square.bClosed && FMath::IsNearlyEqual(Square.Length, 40.f));

	PrismPath::FPath Repeats;
	Repeats.Points = { FVector2f(0.f, 0.f), FVector2f(0.f, 0.f), FVector2f(5.f, 0.f), FVector2f(5.f, 0.f) };
	Repeats.Finish(false);
	TestEqual(TEXT("Repeated points are dropped"), Repeats.Points.Num(), 2);

	PrismPath::FPath Circle;
	PrismPath::MakeCircle(Circle, FVector2f(50.f, 50.f), 20.f, -UE_HALF_PI, 2.f);
	TestTrue(TEXT("Circle: about 2 pi r long"), FMath::IsNearlyEqual(Circle.Length, UE_TWO_PI * 20.f, UE_TWO_PI * 20.f * 0.01f));
	TestTrue(TEXT("Circle: starts at the top"), PointIs(Circle.Points[0], 50.f, 30.f, 0.01f));
	TestTrue(TEXT("Circle: turns clockwise on screen (second point right of the top)"), Circle.Points[1].X > 50.f);

	// A rounded square: corners cut by arcs, starting half way along the left side.
	const TArray<FVector2f> Corners = { FVector2f(0.f, 0.f), FVector2f(10.f, 0.f), FVector2f(10.f, 10.f), FVector2f(0.f, 10.f) };
	PrismPath::FPath Rounded;
	PrismPath::MakeRoundedPolygon(Rounded, Corners, 2.f, 0.5f);
	const float Expected = 4.f * 6.f + UE_TWO_PI * 2.f;
	TestTrue(TEXT("Rounded square: straight sides plus one circle of the radius"), FMath::IsNearlyEqual(Rounded.Length, Expected, Expected * 0.01f));
	TestTrue(TEXT("Rounded square: starts half way along the last side"), PointIs(Rounded.Points[0], 0.f, 5.f));
	bool bCornersCut = true;
	for (const FVector2f& Point : Rounded.Points)
	{
		for (const FVector2f& Corner : Corners)
		{
			// An arc of radius 2 stays r * (sqrt 2 - 1) = 0.83 away from its corner.
			bCornersCut &= FVector2f::Distance(Point, Corner) > 0.8f;
		}
	}
	TestTrue(TEXT("Rounded square: every corner is cut"), bCornersCut);

	PrismPath::FPath Fitted;
	PrismPath::MakeRoundedPolygon(Fitted, Corners, 100.f, 0.5f);
	TestTrue(TEXT("A radius too large is fitted: the square becomes a circle of radius 5"), FMath::IsNearlyEqual(Fitted.Length, UE_TWO_PI * 5.f, UE_TWO_PI * 5.f * 0.01f));

	PrismPath::FPath Sharp;
	PrismPath::MakeRoundedPolygon(Sharp, Corners, 0.f, 0.5f);
	TestTrue(TEXT("Radius 0 keeps sharp corners"), Sharp.Points.Num() == 5 && FMath::IsNearlyEqual(Sharp.Length, 40.f));

	TArray<FVector2f> Pentagon;
	PrismPath::MakePolygonCorners(Pentagon, FVector2f(50.f, 25.f), FVector2f(100.f, 50.f), 5, 0.f);
	TestEqual(TEXT("Pentagon: five corners"), Pentagon.Num(), 5);
	TestTrue(TEXT("Pentagon: the first at the top of its box"), PointIs(Pentagon[0], 50.f, 0.f));
	TestTrue(TEXT("Pentagon: clockwise, the second on the right"), Pentagon[1].X > 50.f);
	bool bInside = true;
	for (const FVector2f& Point : Pentagon)
	{
		bInside &= Point.X >= -0.001f && Point.X <= 100.001f && Point.Y >= -0.001f && Point.Y <= 50.001f;
	}
	TestTrue(TEXT("Pentagon: stretched to its box and inside it"), bInside);
	TArray<FVector2f> Turned;
	PrismPath::MakePolygonCorners(Turned, FVector2f(0.f, 0.f), FVector2f(10.f, 10.f), 4, 45.f);
	TestTrue(TEXT("Rotation turns the corners clockwise"), PointIs(Turned[0], 3.5355f, -3.5355f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPathSubPathTest, "PrismUI.Rendering.PathSubPath", PrismTests::Flags)
bool FPrismPathSubPathTest::RunTest(const FString& Parameters)
{
	using namespace PrismPathTestsPrivate;

	PrismPath::FPath Line;
	PrismPath::MakeLine(Line, FVector2f(0.f, 0.f), FVector2f(10.f, 0.f));
	TArray<FVector2f> Part;
	PrismPath::ExtractSubPath(Line, 2.f, 5.f, Part);
	TestTrue(TEXT("Open: a part inside the line"), Part.Num() == 2 && PointIs(Part[0], 2.f, 0.f) && PointIs(Part[1], 7.f, 0.f));
	PrismPath::ExtractSubPath(Line, -3.f, 5.f, Part);
	TestTrue(TEXT("Open: a part starting before the line is cut at its start"), Part.Num() == 2 && PointIs(Part[0], 0.f, 0.f) && PointIs(Part[1], 2.f, 0.f));
	PrismPath::ExtractSubPath(Line, 8.f, 5.f, Part);
	TestTrue(TEXT("Open: a part running past the end is cut there"), Part.Num() == 2 && PointIs(Part[1], 10.f, 0.f));
	PrismPath::ExtractSubPath(Line, 12.f, 3.f, Part);
	TestEqual(TEXT("Open: a part past the end is empty"), Part.Num(), 0);

	const PrismPath::FPath Square = MakeSquare();
	PrismPath::ExtractSubPath(Square, 35.f, 10.f, Part);
	TestTrue(TEXT("Closed: a part wraps past the end through the first corner"),
		Part.Num() == 3 && PointIs(Part[0], 0.f, 5.f) && PointIs(Part[1], 0.f, 0.f) && PointIs(Part[2], 5.f, 0.f));
	PrismPath::ExtractSubPath(Square, -5.f, 10.f, Part);
	TestTrue(TEXT("Closed: a negative start counts back from the end"), Part.Num() == 3 && PointIs(Part[0], 0.f, 5.f));
	PrismPath::ExtractSubPath(Square, 5.f, 10.f, Part);
	TestTrue(TEXT("Closed: a part over one corner"), Part.Num() == 3 && PointIs(Part[0], 5.f, 0.f) && PointIs(Part[1], 10.f, 0.f) && PointIs(Part[2], 10.f, 5.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPathStrokeTest, "PrismUI.Rendering.PathStroke", PrismTests::Flags)
bool FPrismPathStrokeTest::RunTest(const FString& Parameters)
{
	using namespace PrismPathTestsPrivate;

	const TArray<FVector2f> Segment = { FVector2f(0.f, 0.f), FVector2f(10.f, 0.f) };
	PrismPath::FStrokeMesh Mesh;
	PrismPath::Stroke(Segment, false, 4.f, 1.f, false, Mesh);
	TestTrue(TEXT("Flat ends: four rails per point, three quads"), Mesh.NumVertices() == 8 && Mesh.Indices.Num() == 18);
	// Rails at -2.5 (clear), -1.5 (full), 1.5 (full), 2.5 (clear) around the line, half a pixel of soft edge each side.
	TestTrue(TEXT("Rails sit half a soft edge inside and outside the line's edges"),
		FMath::IsNearlyEqual(FMath::Abs(Mesh.Positions[0].Y), 2.5f) && FMath::IsNearlyEqual(FMath::Abs(Mesh.Positions[1].Y), 1.5f)
		&& Mesh.Alphas[0] == 0.f && Mesh.Alphas[1] == 1.f && Mesh.Alphas[2] == 1.f && Mesh.Alphas[3] == 0.f);

	PrismPath::FStrokeMesh Thin;
	PrismPath::Stroke(Segment, false, 0.5f, 1.f, false, Thin);
	TestTrue(TEXT("A line thinner than a pixel fades"), FMath::IsNearlyEqual(Thin.Alphas[1], 0.5f));

	PrismPath::FStrokeMesh Capped;
	PrismPath::Stroke(Segment, false, 4.f, 1.f, true, Capped);
	float FarthestX = 0.f;
	for (const FVector2f& Position : Capped.Positions)
	{
		FarthestX = FMath::Max(FarthestX, Position.X);
	}
	TestTrue(TEXT("Round caps add a half disc past each end"), Capped.NumVertices() > 8 && FMath::IsNearlyEqual(FarthestX, 12.5f, 0.01f));
	bool bIndicesValid = true;
	for (const uint32 Index : Capped.Indices)
	{
		bIndicesValid &= Index < static_cast<uint32>(Capped.NumVertices());
	}
	TestTrue(TEXT("Every index points at a vertex"), bIndicesValid && Capped.Indices.Num() % 3 == 0);

	const PrismPath::FPath Square = MakeSquare();
	PrismPath::FStrokeMesh Closed;
	PrismPath::Stroke(Square.Points, true, 2.f, 1.f, true, Closed);
	TestTrue(TEXT("Closed: one more side back to the start, no caps"), Closed.NumVertices() == 16 && Closed.Indices.Num() == 4 * 18);
	// The outer rail at a square corner is mitred: on the diagonal, sqrt 2 times the outer offset.
	TestTrue(TEXT("Corners are mitred"), FMath::IsNearlyEqual(FVector2f::Distance(Closed.Positions[0], FVector2f(0.f, 0.f)), 1.5f * UE_SQRT_2, 0.01f));
	return true;
}

#endif
