#include "Slate/PrismProgressRing.h"
#include "Slate/SPrismProgressBar.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismProgressBar.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismProgressRingTestsPrivate
{
	constexpr float Diameter = 100.f;

	/** 100 across with a line of 10: its middle is 45 from the centre. */
	FPrismProgressLayout MakeLayout(int32 Segments = 1, float Gap = 0.f)
	{
		FPrismProgressLayout Layout;
		Layout.Shape = EPrismProgressShape::Ring;
		Layout.Thickness = 10.f;
		Layout.Length = Diameter;
		Layout.Segments = Segments;
		Layout.SegmentGap = Gap;
		return Layout;
	}

	FPrismShapeDesc MakeShape(const FLinearColor& Color, float Radius)
	{
		FPrismShapeDesc Desc;
		Desc.CornerRadii = FVector4f(Radius, Radius, Radius, Radius);
		Desc.Fills.Add(FPrismPaint::MakeSolid(Color));
		return Desc;
	}

	/** The colour drawn last at an angle (degrees clockwise from the top), its alpha the sum of all that is drawn there. */
	FLinearColor At(const FPrismMeshSection& Mesh, float Degrees, float Radius = 45.f)
	{
		const float Angle = FMath::DegreesToRadians(Degrees);
		const FVector2f Point(50.f + Radius * FMath::Sin(Angle), 50.f - Radius * FMath::Cos(Angle));
		FLinearColor Result(0.f, 0.f, 0.f, 0.f);
		for (int32 Index = 0; Index + 2 < Mesh.Indices.Num(); Index += 3)
		{
			const FPrismMeshVertex& A = Mesh.Vertices[Mesh.Indices[Index]];
			const FPrismMeshVertex& B = Mesh.Vertices[Mesh.Indices[Index + 1]];
			const FPrismMeshVertex& C = Mesh.Vertices[Mesh.Indices[Index + 2]];
			const float Area = FVector2f::CrossProduct(B.Position - A.Position, C.Position - A.Position);
			if (FMath::Abs(Area) < 1.e-6f)
			{
				continue;
			}
			const float U = FVector2f::CrossProduct(B.Position - Point, C.Position - Point) / Area;
			const float V = FVector2f::CrossProduct(C.Position - Point, A.Position - Point) / Area;
			if (U >= 0.f && V >= 0.f && U + V <= 1.f)
			{
				const FLinearColor Color = A.Color * U + B.Color * V + C.Color * (1.f - U - V);
				Result = FLinearColor(Color.R, Color.G, Color.B, Result.A + Color.A);
			}
		}
		return Result;
	}

	float CoveredArea(const FPrismMeshSection& Mesh)
	{
		float Area = 0.f;
		for (int32 Index = 0; Index + 2 < Mesh.Indices.Num(); Index += 3)
		{
			const FPrismMeshVertex& A = Mesh.Vertices[Mesh.Indices[Index]];
			const FPrismMeshVertex& B = Mesh.Vertices[Mesh.Indices[Index + 1]];
			const FPrismMeshVertex& C = Mesh.Vertices[Mesh.Indices[Index + 2]];
			Area += 0.5f * FMath::Abs(FVector2f::CrossProduct(B.Position - A.Position, C.Position - A.Position)) * (A.Color.A + B.Color.A + C.Color.A) / 3.f;
		}
		return Area;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProgressRingArcsTest, "PrismUI.ProgressBar.RingArcs", PrismTests::Flags)
bool FPrismProgressRingArcsTest::RunTest(const FString& Parameters)
{
	using namespace PrismProgressRingTestsPrivate;

	FPrismProgressRing::FArcs Arcs;
	const FMargin None(0.f);
	const auto Is = [](const FPrismRingArc& Arc, float StartDegrees, float SweepDegrees, float Radius, float Width)
	{
		return FMath::IsNearlyEqual(FMath::RadiansToDegrees(Arc.Start), StartDegrees, 0.01f) && FMath::IsNearlyEqual(FMath::RadiansToDegrees(Arc.Sweep), SweepDegrees, 0.01f)
			&& FMath::IsNearlyEqual(Arc.Radius, Radius, 0.01f) && FMath::IsNearlyEqual(Arc.Width, Width, 0.01f);
	};

	FPrismProgressRing::ComputeArcs(MakeLayout(), Diameter, 0.f, 0.25f, None, Arcs);
	TestTrue(TEXT("A quarter goes clockwise from the top"), Arcs.Num() == 1 && Is(Arcs[0], 0.f, 90.f, 45.f, 10.f) && !Arcs[0].bClosed);
	FPrismProgressRing::ComputeArcs(MakeLayout(), Diameter, 0.f, 1.f, None, Arcs);
	TestTrue(TEXT("All of it has no ends"), Arcs.Num() == 1 && Arcs[0].bClosed);
	FPrismProgressRing::ComputeArcs(MakeLayout(), Diameter, 0.f, 0.f, None, Arcs);
	TestEqual(TEXT("Nothing is nothing"), Arcs.Num(), 0);

	FPrismProgressLayout Reversed = MakeLayout();
	Reversed.Direction = EPrismProgressDirection::RightToLeft;
	FPrismProgressRing::ComputeArcs(Reversed, Diameter, 0.f, 0.25f, None, Arcs);
	TestTrue(TEXT("Right to left turns the other way"), Arcs.Num() == 1 && Is(Arcs[0], 0.f, -90.f, 45.f, 10.f));

	// Outside 1, inside 3: the line is 6 wide and its middle 1 further out. The sides have no meaning without ends.
	FPrismProgressRing::ComputeArcs(MakeLayout(), Diameter, 0.f, 0.5f, FMargin(9.f, 1.f, 9.f, 3.f), Arcs);
	TestTrue(TEXT("Padding: top outside, bottom inside"), Arcs.Num() == 1 && Is(Arcs[0], 0.f, 180.f, 46.f, 6.f));

	// Four segments with gaps of ten degrees, one of them across the top.
	const float Gap = FMath::DegreesToRadians(10.f) * 45.f;
	FPrismProgressRing::ComputeArcs(MakeLayout(4, Gap), Diameter, 0.f, 0.625f, None, Arcs);
	TestTrue(TEXT("Segments: two whole ones and half the third"), Arcs.Num() == 3 && Is(Arcs[0], 5.f, 80.f, 45.f, 10.f) && Is(Arcs[1], 95.f, 80.f, 45.f, 10.f) && Is(Arcs[2], 185.f, 40.f, 45.f, 10.f));
	FPrismProgressRing::ComputeArcs(MakeLayout(4, Gap), Diameter, 0.f, 1.f, None, Arcs);
	TestTrue(TEXT("The last gap is as wide as the others"), Arcs.Num() == 4 && Is(Arcs[3], 275.f, 80.f, 45.f, 10.f));

	FPrismProgressLayout Thick = MakeLayout();
	Thick.Thickness = 500.f;
	FPrismProgressRing::ComputeArcs(Thick, Diameter, 0.f, 0.5f, None, Arcs);
	TestTrue(TEXT("A line thicker than the ring stops at its middle"), Arcs.Num() == 1 && Is(Arcs[0], 0.f, 180.f, 25.f, 50.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProgressRingMeshTest, "PrismUI.ProgressBar.RingMesh", PrismTests::Flags)
bool FPrismProgressRingMeshTest::RunTest(const FString& Parameters)
{
	using namespace PrismProgressRingTestsPrivate;

	const FPrismShapeDesc Empty;
	const FPrismShapeDesc White = MakeShape(FLinearColor::White, 0.f);
	const FPrismShapeDesc Pill = MakeShape(FLinearColor::White, 99.f);
	const FPrismShapeDesc Red = MakeShape(FLinearColor::Red, 0.f);
	const FPrismProgressLayout Layout = MakeLayout();
	FPrismMeshSection Mesh;
	const float Full = UE_TWO_PI * 45.f * 10.f;

	FPrismProgressRing::Build({ Layout, White, Empty, Empty }, Diameter, 1.f, Mesh);
	TestEqual(TEXT("The track covers a whole ring"), CoveredArea(Mesh), Full, Full * 0.005f);
	FPrismProgressRing::Build({ Layout, Empty, White, Empty, 0.3f }, Diameter, 1.f, Mesh);
	TestEqual(TEXT("Flat ends: the fill covers its share"), CoveredArea(Mesh), Full * 0.3f, Full * 0.005f);
	TestTrue(TEXT("...from the top to its value"), At(Mesh, 2.f).A > 0.99f && At(Mesh, 106.f).A > 0.99f && At(Mesh, 110.f).A < 0.01f && At(Mesh, -2.f).A < 0.01f);

	FPrismProgressRing::Build({ Layout, Empty, Pill, Empty, 0.3f }, Diameter, 1.f, Mesh);
	const float RoundShare = (UE_TWO_PI * 45.f * 0.3f - 10.f) * 10.f + UE_PI * 25.f;
	TestEqual(TEXT("Round ends lie inside the value"), CoveredArea(Mesh), RoundShare, 8.f);
	TestTrue(TEXT("...and reach it in the middle of the line"), At(Mesh, 107.f).A > 0.5f && At(Mesh, 109.5f).A < 0.01f && At(Mesh, 107.f, 49.f).A < 0.1f);
	float Before = 0.f;
	bool bGrows = true;
	for (float Percent = 0.002f; Percent <= 1.f; Percent += 0.002f)
	{
		FPrismProgressRing::Build({ Layout, Empty, Pill, Empty, Percent }, Diameter, 1.f, Mesh);
		const float Area = CoveredArea(Mesh);
		bGrows &= Area > Before && Area < Full * Percent + 1.f;
		Before = Area;
	}
	TestTrue(TEXT("From a dot to the whole ring it only grows, never past its value"), bGrows);

	// Thickness 0 fills the ring to its centre, as it fills a bar's slot: a pie, pointed however thin the slice is.
	FPrismProgressLayout Pie = Layout;
	Pie.Thickness = 0.f;
	for (const float Percent : { 0.02f, 0.3f, 0.75f, 1.f })
	{
		FPrismProgressRing::Build({ Pie, Empty, White, Empty, Percent }, Diameter, 1.f, Mesh);
		TestEqual(FString::Printf(TEXT("Pie of %.0f %%"), Percent * 100.f), CoveredArea(Mesh), UE_PI * 2500.f * Percent, 1.f + 21.f * Percent);
		TestTrue(TEXT("...with straight sides towards the centre"), At(Mesh, 360.f * Percent - 2.f, 48.f).A > 0.99f && At(Mesh, 360.f * Percent - 4.f, 24.f).A > 0.99f && (Percent == 1.f || (At(Mesh, 360.f * Percent + 2.f, 48.f).A < 0.01f && At(Mesh, 360.f * Percent + 4.f, 24.f).A < 0.01f)));
	}

	// Nothing is covered twice, so a translucent fill is even: the largest alpha anywhere is that of one layer.
	float Largest = 0.f;
	for (const float Thickness : { 0.f, 3.f, 10.f })
	{
		Pie.Thickness = Thickness;
		for (const float Percent : { 0.02f, 0.3f, 1.f })
		{
			FPrismProgressRing::Build({ Pie, Empty, White, Empty, Percent }, Diameter, 1.f, Mesh);
			for (float Degrees = 0.37f; Degrees < 360.f; Degrees += 1.13f)
			{
				for (float Radius = 2.3f; Radius < 50.f; Radius += 3.1f)
				{
					Largest = FMath::Max(Largest, At(Mesh, Degrees, Radius).A);
				}
			}
		}
	}
	TestTrue(FString::Printf(TEXT("Nothing is covered twice (%.3f at most)"), Largest), Largest < 1.02f);

	// Track, buffer and fill in this order; a buffer behind the value is not drawn.
	const FPrismShapeDesc Blue = MakeShape(FLinearColor::Blue, 0.f);
	FPrismProgressRing::Build({ Layout, White, Red, Blue, 0.25f, 0.5f }, Diameter, 1.f, Mesh);
	TestTrue(TEXT("Fill, then buffer, then track"), PrismTests::SameRGB(At(Mesh, 45.f), FLinearColor::Red, 0.01f) && PrismTests::SameRGB(At(Mesh, 135.f), FLinearColor::Blue, 0.01f) && PrismTests::SameRGB(At(Mesh, 270.f), FLinearColor::White, 0.01f));
	FPrismProgressRing::Build({ Layout, White, Red, Blue, 0.5f, 0.25f }, Diameter, 1.f, Mesh);
	TestTrue(TEXT("No buffer behind the value"), FMath::IsNearlyEqual(At(Mesh, 45.f).A, 2.f, 0.01f));

	// An angular gradient follows the ring and does not run into its own start, flat, round or closed.
	FPrismPaint Sweep;
	Sweep.Type = EPrismFillType::AngularGradient;
	Sweep.AngleDegrees = 0.f;
	Sweep.Stops = { { 0.f, FLinearColor::Red }, { 1.f, FLinearColor::Blue } };
	Sweep.bInterpolateInSRGB = false;
	for (const float Radius : { 0.f, 99.f })
	{
		FPrismShapeDesc Turning = MakeShape(FLinearColor::White, Radius);
		Turning.Fills[0] = Sweep;
		for (const float Percent : { 0.9f, 1.f })
		{
			FPrismProgressRing::Build({ Layout, Empty, Turning, Empty, Percent }, Diameter, 1.f, Mesh);
			const FLinearColor First = At(Mesh, 3.f);
			const FLinearColor Quarter = At(Mesh, 90.f);
			const FLinearColor Last = At(Mesh, 360.f * Percent - 4.f);
			TestTrue(FString::Printf(TEXT("Angular gradient, radius %.0f, %.0f %%"), Radius, Percent * 100.f), First.B < 0.05f && FMath::IsNearlyEqual(Quarter.B, 0.25f, 0.02f) && Last.B > Percent - 0.05f && Last.R < 1.05f - Percent);
		}
	}

	// Indeterminate: the piece turns, over the top too, and keeps its length.
	bool bTurns = true;
	for (float Phase = 0.f; Phase < 2.f; Phase += 0.13f)
	{
		FPrismProgressRing::Build({ Layout, Empty, White, Empty, 0.f, 0.f, true, Phase }, Diameter, 1.f, Mesh);
		bTurns &= FMath::IsNearlyEqual(CoveredArea(Mesh), Full * Layout.MarqueeFraction, Full * 0.005f) && At(Mesh, Phase * 360.f + 5.f).A > 0.99f && At(Mesh, Phase * 360.f - 5.f).A < 0.01f;
	}
	TestTrue(TEXT("The indeterminate piece goes round"), bTurns);

	// Images have no place on a line.
	FPrismShapeDesc Image = White;
	Image.Fills[0].Type = EPrismFillType::Image;
	FPrismProgressRing::Build({ Layout, Image, Empty, Empty }, Diameter, 1.f, Mesh);
	TestEqual(TEXT("An image fill is left out"), Mesh.Vertices.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProgressRingWidgetTest, "PrismUI.Widgets.ProgressRing", PrismTests::Flags)
bool FPrismProgressRingWidgetTest::RunTest(const FString& Parameters)
{
	UPrismProgressBar* Widget = NewObject<UPrismProgressBar>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		Widget->SetShape(EPrismProgressShape::Ring);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A ring asks for its diameter both ways"), Slate->GetDesiredSize().Equals(FVector2D(64.0, 64.0), 0.01f));
		Widget->SetDirection(EPrismProgressDirection::BottomToTop);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("...in every direction"), Slate->GetDesiredSize().Equals(FVector2D(64.0, 64.0), 0.01f));
		Widget->SetPercent(1.f);
		TestTrue(TEXT("Its value moves as a bar's does"), Widget->GetSlateProgressBar()->IsAnimating());
		Widget->SetShape(EPrismProgressShape::Bar);
		Widget->SetDirection(EPrismProgressDirection::LeftToRight);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Back to a bar"), Slate->GetDesiredSize().Equals(FVector2D(200.0, 8.0), 0.01f));
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
