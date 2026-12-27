#include "Core/PrismTypes.h"
#include "Rendering/PrismShapeMesh.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDashedStrokeTestsPrivate
{
	const FVector2f Size(100.f, 40.f);

	FPrismShapeDesc MakeDesc(float Width, float Dash, float Gap, bool bRoundCaps, float Radius)
	{
		FPrismShapeDesc Desc;
		Desc.CornerRadii = FVector4f(Radius, Radius, Radius, Radius);
		FPrismStrokeLayer Stroke;
		Stroke.Widths = FMargin(Width);
		Stroke.Dash = Dash;
		Stroke.Gap = Gap;
		Stroke.bRoundCaps = bRoundCaps;
		Stroke.Paint = FPrismPaint::MakeSolid(FLinearColor::White);
		Desc.Strokes.Add(Stroke);
		return Desc;
	}

	void Build(const FPrismShapeDesc& Desc, FPrismShapeMesh& OutMesh)
	{
		FPrismShapeBuildParams Params;
		Params.Size = Size;
		FPrismShapeMeshBuilder::Build(Desc, Params, OutMesh);
	}

	/** What the mesh draws at a point: the colours of the triangles over it, their alphas added up. */
	FLinearColor At(const FPrismShapeMesh& Mesh, FVector2f Point)
	{
		FLinearColor Result(0.f, 0.f, 0.f, 0.f);
		for (const FPrismMeshSection& Section : Mesh.GetSections())
		{
			for (int32 Index = 0; Index + 2 < Section.Indices.Num(); Index += 3)
			{
				const FPrismMeshVertex& A = Section.Vertices[Section.Indices[Index]];
				const FPrismMeshVertex& B = Section.Vertices[Section.Indices[Index + 1]];
				const FPrismMeshVertex& C = Section.Vertices[Section.Indices[Index + 2]];
				const float Area = FVector2f::CrossProduct(B.Position - A.Position, C.Position - A.Position);
				if (FMath::Abs(Area) < 1.e-6f)
				{
					continue;
				}
				const float U = FVector2f::CrossProduct(B.Position - Point, C.Position - Point) / Area;
				const float V = FVector2f::CrossProduct(C.Position - Point, A.Position - Point) / Area;
				const float W = 1.f - U - V;
				if (U >= 0.f && V >= 0.f && W >= 0.f)
				{
					const FLinearColor Color = A.Color * U + B.Color * V + C.Color * W;
					Result = FLinearColor(Color.R, Color.G, Color.B, Result.A + Color.A);
				}
			}
		}
		return Result;
	}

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

	/** How many separate dashes a straight walk crosses. */
	int32 CountDashes(const FPrismShapeMesh& Mesh, FVector2f From, FVector2f To)
	{
		int32 Num = 0;
		bool bWasInside = false;
		constexpr int32 Steps = 1000;
		for (int32 Step = 0; Step <= Steps; ++Step)
		{
			const bool bInside = At(Mesh, FMath::Lerp(From, To, (static_cast<float>(Step) + 0.37f) / static_cast<float>(Steps + 1))).A > 0.5f;
			Num += bInside && !bWasInside ? 1 : 0;
			bWasInside = bInside;
		}
		return Num;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDashedStrokeMeshTest, "PrismUI.Rendering.Dashes.Mesh", PrismTests::Flags)
bool FPrismDashedStrokeMeshTest::RunTest(const FString& Parameters)
{
	using namespace PrismDashedStrokeTestsPrivate;

	// A square box. Its stroke's middle is 98 x 38: 7 periods of 14 along the top, 3 (stretched) down a side.
	FPrismShapeMesh Mesh;
	Build(MakeDesc(2.f, 8.f, 6.f, false, 0.f), Mesh);
	TestEqual(TEXT("Dashes along the top: 6 whole ones and the two corners"), CountDashes(Mesh, FVector2f(0.5f, 1.f), FVector2f(99.5f, 1.f)), 8);
	TestEqual(TEXT("Dashes down a side"), CountDashes(Mesh, FVector2f(99.f, 0.5f), FVector2f(99.f, 39.5f)), 4);
	bool bCorners = true;
	for (const FVector2f Corner : { FVector2f(1.f, 1.f), FVector2f(99.f, 1.f), FVector2f(99.f, 39.f), FVector2f(1.f, 39.f) })
	{
		const FVector2f Inward((Corner.X < 50.f ? 1.f : -1.f), (Corner.Y < 20.f ? 1.f : -1.f));
		bCorners &= At(Mesh, Corner + Inward * FVector2f(0.1f, 0.1f)).A > 0.9f && At(Mesh, Corner + Inward * FVector2f(3.f, 0.1f)).A > 0.9f && At(Mesh, Corner + Inward * FVector2f(0.1f, 3.f)).A > 0.9f;
	}
	TestTrue(TEXT("Every square corner has a dash bent around it"), bCorners);
	TestEqual(TEXT("The dashes cover their share of the stroke"), CoveredArea(Mesh), 2.f * 272.f * 8.f / 14.f, 3.f);
	TestTrue(TEXT("Nothing is drawn twice, so a translucent stroke is even"), At(Mesh, FVector2f(1.05f, 1.08f)).A < 1.01f);
	const FBox2f Bounds = Mesh.ComputeVisibleBounds();
	TestTrue(TEXT("An inside stroke stays inside"), Bounds.Min.GetMin() > -0.6f && Bounds.Max.X < 100.6f && Bounds.Max.Y < 40.6f);

	// Rounded: no corner to keep, so the halves mirror each other, with a dash in the middle of the top.
	Build(MakeDesc(3.f, 7.f, 5.f, false, 14.f), Mesh);
	bool bMirrored = true;
	for (float X = 0.63f; X < 50.f; X += 0.9f)
	{
		for (const float Y : { 1.5f, 38.5f })
		{
			bMirrored &= FMath::IsNearlyEqual(At(Mesh, FVector2f(X, Y)).A, At(Mesh, FVector2f(100.f - X, Y)).A, 0.03f);
		}
	}
	TestTrue(TEXT("The left half mirrors the right one"), bMirrored);
	TestTrue(TEXT("A dash in the middle of the top"), At(Mesh, FVector2f(50.1f, 1.4f)).A > 0.9f);

	// Two cuts, two square corners: a dash on both ends of a cut.
	FPrismShapeDesc Cut = MakeDesc(2.f, 5.f, 5.f, false, 0.f);
	Cut.CornerRadii = FVector4f(12.f, 0.f, 12.f, 0.f);
	Cut.bCutCorners = true;
	Cut.Strokes[0].Alignment = EPrismStrokeAlignment::Center;
	Build(Cut, Mesh);
	TestTrue(TEXT("Both ends of a cut have a dash"), At(Mesh, FVector2f(12.1f, 0.1f)).A > 0.9f && At(Mesh, FVector2f(0.1f, 12.1f)).A > 0.9f);
	Cut.CornerRadii = FVector4f(99.f, 99.f, 99.f, 99.f);
	Build(Cut, Mesh);
	TestTrue(TEXT("...and the point where two cuts meet"), At(Mesh, FVector2f(0.4f, 20.1f)).A > 0.9f);

	// Dots.
	Build(MakeDesc(4.f, 0.f, 10.f, true, 0.f), Mesh);
	const int32 NumDots = 2 * 10 + 2 * 4;
	// Small caps have few corners, so a dot this size is an octagon: 0.92 of the disc.
	const float DotShare = CoveredArea(Mesh) / (static_cast<float>(NumDots) * UE_PI * 4.f);
	TestTrue(FString::Printf(TEXT("No length and round caps: dots (%.3f of their discs)"), DotShare), DotShare > 0.9f && DotShare < 1.01f);
	TestTrue(TEXT("A dot on a square corner is a disc too"), At(Mesh, FVector2f(0.9f, 0.9f)).A > 0.4f && At(Mesh, FVector2f(3.1f, 3.1f)).A > 0.4f && At(Mesh, FVector2f(0.4f, 0.4f)).A < 0.3f && At(Mesh, FVector2f(2.9f, 2.8f)).A < 1.01f);

	// Thicker than the corner is large: the dashes follow the round outline, and the shape stays empty outside it.
	for (const float Width : { 11.f, 19.f, 24.f })
	{
		Build(MakeDesc(Width, 30.f, 1.f, false, 10.f), Mesh);
		TestTrue(*FString::Printf(TEXT("Width %g: nothing is drawn outside a round corner"), Width),
			At(Mesh, FVector2f(1.2f, 1.3f)).A < 0.01f && At(Mesh, FVector2f(98.7f, 1.2f)).A < 0.01f && At(Mesh, FVector2f(98.8f, 38.7f)).A < 0.01f && At(Mesh, FVector2f(1.3f, 38.8f)).A < 0.01f);
		int32 Covered = 0;
		int32 Twice = 0;
		for (float Angle = 2.f; Angle < 90.f; Angle += 4.f)
		{
			// Just inside the top left arc.
			const float Radians = FMath::DegreesToRadians(Angle);
			const float Alpha = At(Mesh, FVector2f(10.f - 9.1f * FMath::Cos(Radians), 10.f - 9.1f * FMath::Sin(Radians))).A;
			Covered += Alpha > 0.9f ? 1 : 0;
			Twice += Alpha > 1.01f ? 1 : 0;
		}
		TestTrue(*FString::Printf(TEXT("...the dashes reach the arc (%d of 22)"), Covered), Covered >= 16);
		TestEqual(TEXT("...and are drawn once"), Twice, 0);
	}

	// Too many to count.
	Build(MakeDesc(1.f, 0.f, 0.0001f, false, 0.f), Mesh);
	TestTrue(TEXT("A tiny dash does not fill memory"), Mesh.GetNumVertices() < 4 * 1024 * 20);

	// Thicker than the shape.
	Build(MakeDesc(60.f, 8.f, 6.f, false, 0.f), Mesh);
	TestTrue(TEXT("A stroke as thick as the shape is solid"), At(Mesh, FVector2f(50.3f, 10.2f)).A > 0.9f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDashedStrokeLookTest, "PrismUI.Rendering.Dashes.Look", PrismTests::Flags)
bool FPrismDashedStrokeLookTest::RunTest(const FString& Parameters)
{
	using namespace PrismDashedStrokeTestsPrivate;

	FPrismStroke Stroke(FPrismColor(FLinearColor::White), 2.f);
	FPrismStrokeLayer Solid;
	Stroke.Resolve(nullptr, Solid);
	TestFalse(TEXT("Solid by default"), Solid.IsDashed());
	Stroke.bDashed = true;
	Stroke.bRoundCaps = true;
	FPrismStrokeLayer Dashed;
	Stroke.Resolve(nullptr, Dashed);
	TestTrue(TEXT("Dashed: 8 and 6"), Dashed.IsDashed() && Dashed.Dash == 8.f && Dashed.Gap == 6.f && Dashed.bRoundCaps);
	TestFalse(TEXT("Another look, so a change redraws"), Solid == Dashed);
	Stroke.Width = FPrismScalar(6.f);
	FPrismStrokeLayer Closed;
	Stroke.Resolve(nullptr, Closed);
	TestFalse(TEXT("Round caps as wide as the gap close it"), Closed.IsDashed());
	Stroke.bPerSideWidth = true;
	Stroke.SideWidths = FMargin(1.f, 2.f, 3.f, 4.f);
	FPrismStrokeLayer Uneven;
	Stroke.Resolve(nullptr, Uneven);
	TestFalse(TEXT("With a width per side it stays solid"), Uneven.IsDashed());

	// From solid the gaps open where they will be: the number of dashes does not change on the way.
	const FPrismStrokeLayer Half = FPrismStrokeLayer::Lerp(Solid, Dashed, 0.5f);
	TestEqual(TEXT("Half way the gap is half open"), Half.Gap, 3.f, 0.001f);
	TestEqual(TEXT("...and a dash with its gap is as long as at the end"), Half.Dash + Half.Gap, 14.f, 0.001f);
	TestTrue(TEXT("...with the dashed one's caps"), Half.bRoundCaps);
	TestTrue(TEXT("The same the other way"), FMath::IsNearlyEqual(FPrismStrokeLayer::Lerp(Dashed, Solid, 0.5f).Dash, 11.f, 0.001f));

	// Colours: a gradient along the stroke, and one per side.
	FPrismShapeDesc Desc = MakeDesc(4.f, 8.f, 4.f, false, 0.f);
	FPrismPaint& Paint = Desc.Strokes[0].Paint;
	Paint = FPrismPaint();
	Paint.Type = EPrismFillType::LinearGradient;
	Paint.AngleDegrees = 90.f;
	Paint.Stops = { { 0.f, FLinearColor::Red }, { 1.f, FLinearColor::Blue } };
	Paint.bInterpolateInSRGB = false;
	FPrismShapeMesh Mesh;
	Build(Desc, Mesh);
	const FLinearColor Left = At(Mesh, FVector2f(3.1f, 2.1f));
	const FLinearColor Right = At(Mesh, FVector2f(96.9f, 2.1f));
	TestTrue(TEXT("Dashes take the gradient's colour where they are"), Left.R > 0.9f && Left.B < 0.1f && Right.B > 0.9f && Right.R < 0.1f);

	Desc.Strokes[0].bPerSideColors = true;
	Desc.Strokes[0].SideColors[0] = FLinearColor::Red;
	Desc.Strokes[0].SideColors[1] = FLinearColor::Green;
	Desc.Strokes[0].SideColors[2] = FLinearColor::Blue;
	Desc.Strokes[0].SideColors[3] = FLinearColor::White;
	Build(Desc, Mesh);
	int32 Wrong = 0;
	int32 Seen = 0;
	for (float X = 12.3f; X < 88.f; X += 1.7f)
	{
		const FLinearColor Color = At(Mesh, FVector2f(X, 2.1f));
		if (Color.A > 0.9f)
		{
			++Seen;
			Wrong += PrismTests::SameRGB(Color, FLinearColor::Green, 0.01f) ? 0 : 1;
		}
	}
	TestTrue(TEXT("A colour per side works with dashes"), Seen > 10 && Wrong == 0);
	return true;
}

#endif
