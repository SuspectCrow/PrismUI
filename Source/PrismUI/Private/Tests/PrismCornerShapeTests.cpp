#include "Core/PrismTypes.h"
#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMesh.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismCornerShapeTestsPrivate
{
	using namespace PrismGeom;

	const FVector2f Size(100.f, 40.f);
	const FCornerStyle Cut{ true, 0.f };

	FContour MakeContour(const FRoundedRect& Rect, int32 Segments)
	{
		FContour Contour;
		BuildContour(Rect, Segments, nullptr, Contour);
		return Contour;
	}

	/** Distance from a point to the nearest place on a closed outline. */
	float DistanceTo(const FContour& Outline, FVector2f Point)
	{
		float Best = UE_BIG_NUMBER;
		for (int32 Index = 0; Index < Outline.Num(); ++Index)
		{
			const FVector2f A = Outline.Points[Index];
			const FVector2f Along = Outline.Points[(Index + 1) % Outline.Num()] - A;
			const float Share = Along.SizeSquared() > UE_SMALL_NUMBER ? FMath::Clamp(FVector2f::DotProduct(Point - A, Along) / Along.SizeSquared(), 0.f, 1.f) : 0.f;
			Best = FMath::Min(Best, (Point - A - Along * Share).Size());
		}
		return Best;
	}

	/** The least and the most distance of an outline's points from another outline. */
	FVector2f DistanceRange(const FContour& Points, const FContour& Outline)
	{
		FVector2f Range(UE_BIG_NUMBER, 0.f);
		for (const FVector2f& Point : Points.Points)
		{
			const float Distance = DistanceTo(Outline, Point);
			Range = FVector2f(FMath::Min(Range.X, Distance), FMath::Max(Range.Y, Distance));
		}
		return Range;
	}

	bool HasPoint(const FContour& Contour, FVector2f Point)
	{
		return Contour.Points.ContainsByPredicate([Point](const FVector2f& Each) { return Each.Equals(Point, 0.01f); });
	}

	bool IsConvex(const FContour& Contour)
	{
		for (int32 Index = 0; Index < Contour.Num(); ++Index)
		{
			const FVector2f A = Contour.Points[Index];
			const FVector2f B = Contour.Points[(Index + 1) % Contour.Num()];
			const FVector2f C = Contour.Points[(Index + 2) % Contour.Num()];
			if ((B.X - A.X) * (C.Y - B.Y) - (B.Y - A.Y) * (C.X - B.X) < -1.e-3f)
			{
				return false;
			}
		}
		return true;
	}

	/** The area a mesh covers, each triangle weighed by its average alpha. */
	float CoveredArea(const FPrismShapeMesh& Mesh)
	{
		float Area = 0.f;
		for (const FPrismMeshSection& Section : Mesh.GetSections())
		{
			for (int32 Index = 0; Index + 2 < Section.Indices.Num(); Index += 3)
			{
				const FPrismMeshVertex& A = Section.Vertices[Section.Indices[Index]];
				const FPrismMeshVertex& B = Section.Vertices[Section.Indices[Index + 1]];
				const FPrismMeshVertex& C = Section.Vertices[Section.Indices[Index + 2]];
				Area += 0.5f * FMath::Abs(FVector2f::CrossProduct(B.Position - A.Position, C.Position - A.Position)) * (A.Color.A + B.Color.A + C.Color.A) / 3.f;
			}
		}
		return Area;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCutCornerTest, "PrismUI.Rendering.Corners.Cut", PrismTests::Flags)
bool FPrismCutCornerTest::RunTest(const FString& Parameters)
{
	using namespace PrismCornerShapeTestsPrivate;

	// Two corners cut, two square: the plate of a sci-fi panel.
	const FRoundedRect Plate = FRoundedRect::Make(Size, FVector4f(12.f, 0.f, 12.f, 0.f), Cut);
	const FContour Outline = MakeContour(Plate, 1);
	TestTrue(TEXT("The cut runs straight between its two ends"), HasPoint(Outline, FVector2f(0.f, 12.f)) && HasPoint(Outline, FVector2f(12.f, 0.f)));
	TestTrue(TEXT("A radius of 0 stays square"), HasPoint(Outline, FVector2f(100.f, 0.f)) && HasPoint(Outline, FVector2f(0.f, 40.f)));
	TestTrue(TEXT("Points between the ends stay on the cut"), DistanceRange(MakeContour(Plate, 9), Outline).Y < 0.001f);

	// A stroke is as thick along the cut as along the sides.
	const FVector2f Inside = DistanceRange(MakeContour(Plate.Offset(-5.f), 1), Outline);
	TestTrue(FString::Printf(TEXT("Moved in by 5, it is 5 away everywhere (%.3f, %.3f)"), Inside.X, Inside.Y), FMath::IsNearlyEqual(Inside.X, 5.f, 0.01f) && FMath::IsNearlyEqual(Inside.Y, 5.f, 0.01f));
	const FVector2f Outside = DistanceRange(Outline, MakeContour(Plate.Offset(3.f), 1));
	TestTrue(FString::Printf(TEXT("Moved out by 3, it is 3 away (%.3f, %.3f)"), Outside.X, Outside.Y), FMath::IsNearlyEqual(Outside.X, 3.f, 0.01f) && FMath::IsNearlyEqual(Outside.Y, 3.f, 0.01f));
	TestTrue(TEXT("Moved in past the cut, the corner is square"), Plate.Offset(-19.9f).Radii[1].IsZero());

	// Only the bottom side moves: the cut tapers from nothing to the full thickness.
	const FContour Taper = MakeContour(FRoundedRect::Make(Size, FVector4f(0.f, 0.f, 0.f, 12.f), Cut).Inset(0.f, 0.f, 0.f, 4.f), 1);
	TestTrue(TEXT("A side without a stroke keeps the cut's end"), HasPoint(Taper, FVector2f(0.f, 28.f)));
	TestTrue(TEXT("...and at the side with one the cut has its thickness"),
		HasPoint(Taper, FVector2f(12.f + 4.f * FMath::Tan(UE_PI / 8.f), 36.f)));

	// Cuts of half the height make pointed ends. The point moves in farther than the sides, or the stroke would be thin.
	const FRoundedRect Pointed = FRoundedRect::Make(Size, FVector4f(99.f, 99.f, 99.f, 99.f), Cut);
	TestTrue(TEXT("Cuts that do not fit meet in a point"), HasPoint(MakeContour(Pointed, 1), FVector2f(0.f, 20.f)));
	const FContour PointedIn = MakeContour(Pointed.Offset(-4.f), 1);
	TestTrue(TEXT("The point of the inner outline"), HasPoint(PointedIn, FVector2f(4.f * UE_SQRT_2, 20.f)));
	const FVector2f PointedRange = DistanceRange(PointedIn, MakeContour(Pointed, 1));
	TestTrue(FString::Printf(TEXT("...is 4 from both cuts, as the rest (%.3f, %.3f)"), PointedRange.X, PointedRange.Y),
		FMath::IsNearlyEqual(PointedRange.X, 4.f, 0.01f) && FMath::IsNearlyEqual(PointedRange.Y, 4.f, 0.01f));
	TestTrue(TEXT("Moved in past its middle it is still an outline"), IsConvex(MakeContour(Pointed.Offset(-30.f), 4)));

	// The mesh: a solid plate covers its area, a stroke its length times its width.
	FPrismShapeDesc Desc;
	Desc.CornerRadii = FVector4f(12.f, 12.f, 12.f, 12.f);
	Desc.bCutCorners = true;
	Desc.Fills.Add(FPrismPaint::MakeSolid(FLinearColor::White));
	FPrismShapeBuildParams Params;
	Params.Size = Size;
	FPrismShapeMesh Mesh;
	FPrismShapeMeshBuilder::Build(Desc, Params, Mesh);
	TestEqual(TEXT("Filled area"), CoveredArea(Mesh), 100.f * 40.f - 2.f * 12.f * 12.f, 2.f);
	TestTrue(FString::Printf(TEXT("A cut costs two points a corner (%d vertices)"), Mesh.GetNumVertices()), Mesh.GetNumVertices() <= 17);

	Desc.Fills.Reset();
	FPrismStrokeLayer Stroke;
	Stroke.Widths = FMargin(4.f);
	Stroke.Paint = FPrismPaint::MakeSolid(FLinearColor::White);
	Desc.Strokes.Add(Stroke);
	FPrismShapeMeshBuilder::Build(Desc, Params, Mesh);
	const float Perimeter = 2.f * (76.f + 16.f) + 4.f * 12.f * UE_SQRT_2;
	// Eight turns of 45 degrees: the inner outline is shorter by 2 tan(22.5) of the width at each.
	const float StrokeArea = 4.f * Perimeter - 8.f * 16.f * FMath::Tan(UE_PI / 8.f);
	TestEqual(TEXT("Stroked area"), CoveredArea(Mesh), StrokeArea, 3.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSmoothCornerTest, "PrismUI.Rendering.Corners.Smooth", PrismTests::Flags)
bool FPrismSmoothCornerTest::RunTest(const FString& Parameters)
{
	using namespace PrismCornerShapeTestsPrivate;

	const FVector2f Square(100.f, 100.f);
	const FVector4f Radii(20.f, 20.f, 20.f, 20.f);
	const FRoundedRect Round = FRoundedRect::Make(Square, Radii);
	const FContour RoundOutline = MakeContour(Round, 64);

	for (const float Smoothing : { 0.25f, 0.6f, 1.f })
	{
		const FRoundedRect Rect = FRoundedRect::Make(Square, Radii, FCornerStyle{ false, Smoothing });
		const FContour Fine = MakeContour(Rect, 64);
		const FString Name = FString::Printf(TEXT("Smoothing %.2f"), Smoothing);
		TestEqual(Name + TEXT(": the corner takes (1 + smoothing) times the radius of its sides"), Rect.GetReach(0).X, 20.f * (1.f + Smoothing), 0.001f);
		TestTrue(Name + TEXT(": convex"), IsConvex(Fine));
		TestTrue(Name + TEXT(": the middle of the corner is the circle's"), DistanceTo(RoundOutline, Fine.Points[32]) < 0.01f);
		const float Farthest = DistanceRange(Fine, RoundOutline).Y;
		TestTrue(FString::Printf(TEXT("%s: it leaves the circle by up to %.3f, no more than 3.5 %% of the radius"), *Name, Farthest), Farthest > 0.01f && Farthest < 0.7f);

		// The points the mesh uses: a tenth of a pixel, as for an arc.
		const float Error = DistanceRange(Fine, MakeContour(Rect, ComputeCornerSegments(Rect.GetMaxRadius()))).Y;
		TestTrue(FString::Printf(TEXT("%s: the mesh's outline is %.3f px off"), *Name, Error), Error < 0.12f);

		// Offsets: a stroke's other edge is as far away everywhere.
		for (const float Offset : { -8.f, 6.f })
		{
			const FVector2f Range = DistanceRange(MakeContour(Rect.Offset(Offset), 64), Fine);
			TestTrue(FString::Printf(TEXT("%s: moved by %.0f it is %.3f to %.3f away"), *Name, Offset, Range.X, Range.Y),
				Range.X > FMath::Abs(Offset) - 0.15f && Range.Y < FMath::Abs(Offset) + 0.15f);
		}
	}

	// No smoothing is the arc, point for point.
	TestTrue(TEXT("Smoothing 0 is the round corner"), MakeContour(FRoundedRect::Make(Square, Radii, FCornerStyle{ false, 0.f }), 12).Points == MakeContour(Round, 12).Points);

	// Without room the smoothing goes first and the radius stays.
	const FCornerStyle Full{ false, 1.f };
	const FRoundedRect Pill = FRoundedRect::Make(Size, FVector4f(99.f, 99.f, 99.f, 99.f), Full);
	TestTrue(TEXT("A full radius is a half circle"), FMath::IsNearlyEqual(Pill.Radii[0].X, 20.f, 0.001f) && Pill.Smoothing[0] < 0.001f);
	const FRoundedRect Tight = FRoundedRect::Make(Size, FVector4f(16.f, 16.f, 16.f, 16.f), Full);
	TestTrue(TEXT("Half the room, half of the smoothing's share"), FMath::IsNearlyEqual(Tight.Radii[0].X, 16.f, 0.001f) && FMath::IsNearlyEqual(Tight.GetReach(0).Y, 20.f, 0.001f));
	const FRoundedRect Mixed = FRoundedRect::Make(Size, FVector4f(30.f, 0.f, 8.f, 0.f), Full);
	TestTrue(TEXT("Each corner has its own"), FMath::IsNearlyEqual(Mixed.GetReach(0).Y, 40.f, 0.001f) && FMath::IsNearlyEqual(Mixed.Smoothing[2], 1.f, 0.001f) && Mixed.GetReach(1).IsZero());
	TestTrue(TEXT("...and the outline is whole"), IsConvex(MakeContour(Mixed, 24)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCutCornerShadowTest, "PrismUI.Rendering.Corners.CutShadow", PrismTests::Flags)
bool FPrismCutCornerShadowTest::RunTest(const FString& Parameters)
{
	using namespace PrismCornerShapeTestsPrivate;

	// Against a blur summed up cell by cell.
	const FRoundedRect Rect = FRoundedRect::Make(FVector2f(60.f, 30.f), FVector4f(15.f, 0.f, 6.f, 15.f), Cut);
	const auto IsInside = [&Rect](FVector2f Point)
	{
		const FVector2f FromMin = Point - Rect.Min;
		const FVector2f FromMax = Rect.Max - Point;
		return FromMin.GetMin() > 0.f && FromMax.GetMin() > 0.f
			&& FromMin.X + FromMin.Y > 15.f && FromMax.X + FromMax.Y > 6.f && FromMin.X + FromMax.Y > 15.f;
	};
	for (const float Sigma : { 1.5f, 6.f })
	{
		const FBlurredRect Blurred(Rect, Sigma);
		float Worst = 0.f;
		for (const FVector2f Point : { FVector2f(7.5f, 7.5f), FVector2f(0.f, 0.f), FVector2f(15.f, 0.f), FVector2f(0.f, 15.f), FVector2f(30.f, 15.f),
			FVector2f(60.f, 0.f), FVector2f(57.f, 27.f), FVector2f(4.f, 26.f), FVector2f(-3.f, 15.f), FVector2f(12.f, 9.f) })
		{
			const float Step = Sigma / 8.f;
			float Sum = 0.f;
			float Total = 0.f;
			for (int32 X = -32; X <= 32; ++X)
			{
				for (int32 Y = -32; Y <= 32; ++Y)
				{
					const FVector2f Offset(static_cast<float>(X) * Step + Step * 0.31f, static_cast<float>(Y) * Step + Step * 0.17f);
					const float Weight = FMath::Exp(-0.5f * Offset.SizeSquared() / (Sigma * Sigma));
					Total += Weight;
					Sum += IsInside(Point + Offset) ? Weight : 0.f;
				}
			}
			Worst = FMath::Max(Worst, FMath::Abs(Blurred.Coverage(Point) - Sum / Total));
		}
		TestTrue(FString::Printf(TEXT("Blur %.1f: within %.4f of the true blur"), Sigma, Worst), Worst < 0.03f);
	}

	// The bands of a drop shadow: whole outlines around the shape, each inside the next.
	FContour Previous = MakeContour(Rect, 8);
	for (const float Grown : { 2.f, 6.f, 14.f })
	{
		const FRoundedRect Band = Rect.GrowRounded(Grown, Grown, Grown, Grown, Grown);
		const FContour Contour = MakeContour(Band, 8);
		TestTrue(FString::Printf(TEXT("Grown by %.0f: convex and around the one before"), Grown), IsConvex(Contour) && DistanceRange(Previous, Contour).X > 1.f);
		Previous = Contour;
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCornerShapeLookTest, "PrismUI.Rendering.Corners.Look", PrismTests::Flags)
bool FPrismCornerShapeLookTest::RunTest(const FString& Parameters)
{
	FPrismShapeAppearance Appearance = FPrismShapeAppearance::MakeSolid(FPrismColor(FLinearColor::White), FPrismCornerRadius(10.f));
	FPrismShapeDesc Round;
	Appearance.Resolve(nullptr, Round);
	TestTrue(TEXT("Round by default"), !Round.bCutCorners && Round.CornerSmoothing == 0.f);

	Appearance.CornerShape = EPrismCornerShape::Cut;
	FPrismShapeDesc Cut;
	Appearance.Resolve(nullptr, Cut);
	TestTrue(TEXT("Cut, without the smoothing that belongs to Smooth"), Cut.bCutCorners && Cut.CornerSmoothing == 0.f);

	Appearance.CornerShape = EPrismCornerShape::Smooth;
	FPrismShapeDesc Smooth;
	Appearance.Resolve(nullptr, Smooth);
	TestTrue(TEXT("Smooth"), !Smooth.bCutCorners && FMath::IsNearlyEqual(Smooth.CornerSmoothing, 0.6f));
	TestTrue(TEXT("Each is a look of its own, so a change redraws"), Round != Cut && Round != Smooth && Cut != Smooth);

	FPrismShapeDesc Between;
	FPrismShapeDesc::Lerp(Round, Smooth, 0.5f, Between);
	TestEqual(TEXT("Round to smooth blends"), Between.CornerSmoothing, 0.3f, 0.001f);
	FPrismShapeDesc::Lerp(Round, Cut, 0.4f, Between);
	TestFalse(TEXT("Round to cut changes half way: before"), Between.bCutCorners);
	FPrismShapeDesc::Lerp(Round, Cut, 0.6f, Between);
	TestTrue(TEXT("...and after"), Between.bCutCorners);

	// A fill with its own corners has the shape's kind of corner.
	Cut.Fills[0].Padding = FMargin(10.f);
	Cut.Fills[0].bHasCornerRadii = true;
	Cut.Fills[0].CornerRadii = FVector4f(8.f, 8.f, 8.f, 8.f);
	FPrismShapeBuildParams Params;
	Params.Size = FVector2f(100.f, 60.f);
	FPrismShapeMesh Mesh;
	FPrismShapeMeshBuilder::Build(Cut, Params, Mesh);
	bool bOutside = false;
	for (const FPrismMeshSection& Section : Mesh.GetSections())
	{
		for (const FPrismMeshVertex& Vertex : Section.Vertices)
		{
			bOutside |= (Vertex.Position.X - 10.f) + (Vertex.Position.Y - 10.f) < 8.f - 1.f;
		}
	}
	TestTrue(TEXT("The padded fill's corner is cut too"), Mesh.GetNumVertices() > 0 && !bOutside);
	return true;
}

#endif
