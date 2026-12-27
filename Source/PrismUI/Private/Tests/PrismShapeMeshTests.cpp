#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMesh.h"
#include "Rendering/PrismShapeMeshWriter.h"
#include "Rendering/PrismShapePainter.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/SVirtualWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismShapeMeshTestsPrivate
{
	const FVector2f TestSize(100.f, 40.f);

	void Build(const FPrismShapeDesc& Desc, FPrismShapeMesh& OutMesh, float PixelScale = 1.f, FVector2f Size = TestSize)
	{
		FPrismShapeBuildParams Params;
		Params.Size = Size;
		Params.PixelScale = PixelScale;
		FPrismShapeMeshBuilder::Build(Desc, Params, OutMesh);
	}

	/** Every index points at a vertex, triangles are whole and no position is NaN. */
	bool IsWellFormed(const FPrismShapeMesh& Mesh)
	{
		for (const FPrismMeshSection& Section : Mesh.GetSections())
		{
			if (Section.Indices.Num() % 3 != 0)
			{
				return false;
			}
			for (const SlateIndex Index : Section.Indices)
			{
				if (!Section.Vertices.IsValidIndex(static_cast<int32>(Index)))
				{
					return false;
				}
			}
			for (const FPrismMeshVertex& Vertex : Section.Vertices)
			{
				if (!FMath::IsFinite(Vertex.Position.X) || !FMath::IsFinite(Vertex.Position.Y) || !FMath::IsFinite(Vertex.Color.A))
				{
					return false;
				}
			}
		}
		return true;
	}

	bool BoundsNear(const FBox2f& Bounds, float MinX, float MinY, float MaxX, float MaxY, float Tolerance)
	{
		return FMath::IsNearlyEqual(Bounds.Min.X, MinX, Tolerance) && FMath::IsNearlyEqual(Bounds.Min.Y, MinY, Tolerance)
			&& FMath::IsNearlyEqual(Bounds.Max.X, MaxX, Tolerance) && FMath::IsNearlyEqual(Bounds.Max.Y, MaxY, Tolerance);
	}

	FPrismShapeDesc MakeSolid(const FLinearColor& Color, float Radius)
	{
		FPrismShapeDesc Desc;
		Desc.CornerRadii = FVector4f(Radius, Radius, Radius, Radius);
		Desc.Fills.Add(FPrismPaint::MakeSolid(Color));
		return Desc;
	}

	FPrismStrokeLayer MakeStroke(EPrismStrokeAlignment Alignment, float Width, const FLinearColor& Color)
	{
		FPrismStrokeLayer Stroke;
		Stroke.Alignment = Alignment;
		Stroke.Widths = FMargin(Width);
		Stroke.Paint = FPrismPaint::MakeSolid(Color);
		return Stroke;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshFillTest, "PrismUI.Rendering.Mesh.Fill", PrismTests::Flags)
bool FPrismMeshFillTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	FPrismShapeMesh Mesh;

	Build(FPrismShapeDesc(), Mesh);
	TestEqual(TEXT("An empty description builds nothing"), Mesh.GetSections().Num(), 0);

	const FLinearColor Translucent(0.2f, 0.6f, 1.f, 0.3f);
	const FPrismShapeDesc Solid = MakeSolid(Translucent, 8.f);

	Build(Solid, Mesh, 1.f, FVector2f(0.f, 40.f));
	TestEqual(TEXT("A zero-sized shape builds nothing"), Mesh.GetSections().Num(), 0);

	Build(Solid, Mesh);
	TestEqual(TEXT("A solid fill is one section"), Mesh.GetSections().Num(), 1);
	TestTrue(TEXT("Solid fill mesh is well formed"), IsWellFormed(Mesh));
	TestTrue(TEXT("Solid fill has triangles"), Mesh.GetNumTriangles() > 0);
	TestTrue(TEXT("Fill covers the shape, give or take the anti-aliasing fringe"), BoundsNear(Mesh.ComputeVisibleBounds(), 0.f, 0.f, 100.f, 40.f, 0.75f));

	// The cause of dark outlines on translucent rounded boxes is a fringe that fades to black. Here the fringe keeps
	// the fill's colour and only its alpha falls.
	bool bFringeKeepsColor = true;
	bool bHasTransparentFringe = false;
	for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
	{
		bFringeKeepsColor &= PrismTests::SameRGB(Vertex.Color, Translucent);
		bHasTransparentFringe |= Vertex.Color.A == 0.f;
	}
	TestTrue(TEXT("Every vertex has the fill colour"), bFringeKeepsColor);
	TestTrue(TEXT("The fringe fades to zero alpha"), bHasTransparentFringe);

	// Shape opacity multiplies the alpha of what is drawn.
	FPrismShapeDesc Faded = MakeSolid(FLinearColor::White, 0.f);
	Faded.Opacity = 0.5f;
	Build(Faded, Mesh);
	float MaxAlpha = 0.f;
	for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
	{
		MaxAlpha = FMath::Max(MaxAlpha, Vertex.Color.A);
	}
	TestEqual(TEXT("Opacity scales the alpha"), MaxAlpha, 0.5f, 0.001f);

	// A finer pixel grid gives a thinner fringe, so the visible fill comes closer to the true edge.
	Build(Solid, Mesh, 4.f);
	TestTrue(TEXT("Fringe shrinks with the pixel scale"), BoundsNear(Mesh.ComputeVisibleBounds(), 0.f, 0.f, 100.f, 40.f, 0.2f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshFillPaddingTest, "PrismUI.Rendering.Mesh.FillPadding", PrismTests::Flags)
bool FPrismMeshFillPaddingTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	FPrismShapeMesh Mesh;
	FPrismShapeDesc Desc = MakeSolid(FLinearColor::White, 12.f);
	Desc.Fills[0].Padding = FMargin(10.f, 4.f, 20.f, 6.f);
	Build(Desc, Mesh);
	TestTrue(TEXT("A padded fill is well formed"), IsWellFormed(Mesh));
	TestTrue(TEXT("...and covers the shape less its padding on each side"), BoundsNear(Mesh.ComputeVisibleBounds(), 10.f, 4.f, 80.f, 34.f, 0.75f));
	TestFalse(TEXT("A padded opaque fill does not cover the shape"), Desc.HasOpaqueFill());

	// Corners: the shape's 12, made smaller by the padding, so a point the inset rect would cover is left out.
	const auto MaxAlphaNear = [&Mesh](FVector2f Point, float Distance)
	{
		float MaxAlpha = 0.f;
		for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
		{
			if (FVector2f::Distance(Vertex.Position, Point) <= Distance)
			{
				MaxAlpha = FMath::Max(MaxAlpha, Vertex.Color.A);
			}
		}
		return MaxAlpha;
	};
	Desc.Fills[0].Padding = FMargin(4.f);
	Build(Desc, Mesh);
	TestEqual(TEXT("Without its own corners the inner corner is rounded"), MaxAlphaNear(FVector2f(4.f, 4.f), 1.f), 0.f);
	Desc.Fills[0].bHasCornerRadii = true;
	Desc.Fills[0].CornerRadii = FVector4f(0.f, 0.f, 0.f, 0.f);
	Build(Desc, Mesh);
	TestTrue(TEXT("Its own corners (0 here) replace the shape's"), MaxAlphaNear(FVector2f(4.f, 4.f), 1.f) > 0.f);

	// Below 0 the layer reaches past that side, and the shape says so.
	FPrismShapeDesc Marker;
	Marker.Fills.Add(FPrismPaint::MakeSolid(FLinearColor::White));
	Marker.Fills[0].Padding = FMargin(-12.f, 4.f, 0.f, -2.f);
	Build(Marker, Mesh);
	FBox2f Bounds(ForceInit);
	for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
	{
		if (Vertex.Color.A > 0.5f)
		{
			Bounds += Vertex.Position;
		}
	}
	TestTrue(FString::Printf(TEXT("A negative padding draws past the edge (%s)"), *Bounds.ToString()),
		FMath::IsNearlyEqual(Bounds.Min.X, -12.f, 0.6f) && FMath::IsNearlyEqual(Bounds.Min.Y, 4.f, 0.6f));
	TestTrue(TEXT("...and counts as overflow"), Marker.ComputeOverflow() == FMargin(12.f, 0.f, 0.f, 2.f));

	// A gradient spans the padded area: red at its left edge, blue at its right one.
	FPrismPaint Gradient;
	Gradient.Type = EPrismFillType::LinearGradient;
	Gradient.AngleDegrees = 90.f;
	Gradient.Stops.Add({ 0.f, FLinearColor::Red });
	Gradient.Stops.Add({ 1.f, FLinearColor::Blue });
	Gradient.Padding = FMargin(20.f, 0.f, 20.f, 0.f);
	FPrismShapeDesc GradientDesc;
	GradientDesc.Fills.Add(Gradient);
	Build(GradientDesc, Mesh);
	float MinX = TNumericLimits<float>::Max();
	FLinearColor LeftColor = FLinearColor::Transparent;
	for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
	{
		if (Vertex.Color.A >= 1.f && Vertex.Position.X < MinX)
		{
			MinX = Vertex.Position.X;
			LeftColor = Vertex.Color;
		}
	}
	TestTrue(TEXT("The gradient starts at the padded edge"), FMath::IsNearlyEqual(MinX, 20.f, 0.75f) && LeftColor.R > 0.95f && LeftColor.B < 0.05f);

	// Padding blends between states; a padding of 0 with no corners is the plain fill.
	FPrismPaint Plain = FPrismPaint::MakeSolid(FLinearColor::White);
	FPrismPaint Padded = Plain;
	Padded.Padding = FMargin(8.f);
	TestEqual(TEXT("Padding blends halfway"), FPrismPaint::Lerp(Plain, Padded, 0.5f).Padding.Left, 4.f, 0.001f);
	TestFalse(TEXT("No padding, no corners: no geometry of its own"), Plain.HasOwnGeometry());
	TestTrue(TEXT("Padding changes the paint"), Plain != Padded);

	// From the details panel: a token pads all four sides, values pad each side, never below 0.
	const UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();
	FPrismFill Fill{ FPrismColor(FLinearColor::White) };
	Fill.Padding = FPrismPadding(FName(TEXT("Spacing.2")));
	FPrismPaint Resolved;
	Fill.Resolve(Theme, Resolved);
	TestTrue(TEXT("A padding token sets every side"), Resolved.Padding == FMargin(Theme->GetNumber(TEXT("Spacing.2"))));
	Fill.Padding = FPrismPadding();
	Fill.Padding.Values = FMargin(1.f, 2.f, -3.f, 4.f);
	Fill.bOverrideCornerRadius = true;
	Fill.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Md")));
	Fill.Resolve(Theme, Resolved);
	TestTrue(TEXT("Values set each side, a negative one stays"), Resolved.Padding == FMargin(1.f, 2.f, -3.f, 4.f));
	TestTrue(TEXT("Its own corners take a token too"), Resolved.bHasCornerRadii && Resolved.CornerRadii.X == Theme->GetNumber(TEXT("Radius.Md")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshGradientTest, "PrismUI.Rendering.Mesh.Gradient", PrismTests::Flags)
bool FPrismMeshGradientTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	FPrismPaint Paint;
	Paint.Type = EPrismFillType::LinearGradient;
	Paint.AngleDegrees = 90.f;
	Paint.Stops.Add({ 0.f, FLinearColor::Red });
	Paint.Stops.Add({ 1.f, FLinearColor::Blue });

	// CSS and Figma conventions for the gradient line.
	TestEqual(TEXT("90 degrees starts on the left"), Paint.LinearT(FVector2f(0.f, 20.f), TestSize), 0.f, 0.001f);
	TestEqual(TEXT("90 degrees ends on the right"), Paint.LinearT(FVector2f(100.f, 20.f), TestSize), 1.f, 0.001f);
	Paint.AngleDegrees = 180.f;
	TestEqual(TEXT("180 degrees starts at the top"), Paint.LinearT(FVector2f(50.f, 0.f), TestSize), 0.f, 0.001f);
	TestEqual(TEXT("180 degrees ends at the bottom"), Paint.LinearT(FVector2f(50.f, 40.f), TestSize), 1.f, 0.001f);
	Paint.AngleDegrees = 90.f;

	// Black to white at the halfway point: sRGB 0.5, which is 0.214 in linear light. A linear blend would give 0.5.
	FPrismPaint Grey;
	Grey.Type = EPrismFillType::LinearGradient;
	Grey.Stops.Add({ 0.f, FLinearColor::Black });
	Grey.Stops.Add({ 1.f, FLinearColor::White });
	TestEqual(TEXT("Stops blend in sRGB like Figma"), Grey.EvaluateStops(0.5f).R, 0.2140f, 0.002f);
	Grey.bInterpolateInSRGB = false;
	TestEqual(TEXT("Linear blending is available"), Grey.EvaluateStops(0.5f).R, 0.5f, 0.001f);

	FPrismPaint Angular;
	Angular.Type = EPrismFillType::AngularGradient;
	Angular.AngleDegrees = 0.f;
	TestEqual(TEXT("Angular: right is a quarter turn"), Angular.AngularT(FVector2f(100.f, 20.f), TestSize), 0.25f, 0.001f);
	TestEqual(TEXT("Angular: down is half a turn"), Angular.AngularT(FVector2f(50.f, 40.f), TestSize), 0.5f, 0.001f);
	TestEqual(TEXT("Angular: left is three quarters"), Angular.AngularT(FVector2f(0.f, 20.f), TestSize), 0.75f, 0.001f);

	FPrismPaint Radial;
	Radial.Type = EPrismFillType::RadialGradient;
	TestEqual(TEXT("Radial: zero at the centre"), Radial.RadialT(FVector2f(50.f, 20.f), TestSize), 0.f, 0.001f);
	TestEqual(TEXT("Radial: one at the radius"), Radial.RadialT(FVector2f(100.f, 20.f), TestSize), 1.f, 0.001f);

	// The mesh approximates each gradient with vertex colours: every visible vertex must carry the colour the paint
	// has at that position.
	for (const EPrismFillType Type : { EPrismFillType::LinearGradient, EPrismFillType::RadialGradient, EPrismFillType::AngularGradient })
	{
		FPrismPaint Gradient = Paint;
		Gradient.Type = Type;
		Gradient.AngleDegrees = 30.f;
		Gradient.Stops.Insert(FPrismPaintStop{ 0.4f, FLinearColor::Green }, 1);

		FPrismShapeDesc Desc;
		Desc.CornerRadii = FVector4f(12.f, 0.f, 6.f, 20.f);
		Desc.Fills.Add(Gradient);

		FPrismShapeMesh Mesh;
		Build(Desc, Mesh);
		TestTrue(FString::Printf(TEXT("Gradient %d mesh is well formed"), static_cast<int32>(Type)), IsWellFormed(Mesh));
		TestEqual(FString::Printf(TEXT("Gradient %d is one section"), static_cast<int32>(Type)), Mesh.GetSections().Num(), 1);

		int32 NumMismatched = 0;
		if (Mesh.GetSections().Num() == 1)
		{
			const FVector2f Center = Gradient.Center * TestSize;
			for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
			{
				// An angular gradient has no single colour at its centre or on its seam: the wedges there carry the
				// colour of their own slice.
				const bool bOnSeam = Type == EPrismFillType::AngularGradient
					&& ((Vertex.Position - Center).Size() < 0.5f || FMath::Min(Gradient.AngularT(Vertex.Position, TestSize), 1.f - Gradient.AngularT(Vertex.Position, TestSize)) < 0.03f);
				if (Vertex.Color.A <= 0.f || bOnSeam)
				{
					continue;
				}
				if (!PrismTests::SameRGB(Vertex.Color, Gradient.Evaluate(Vertex.Position, TestSize), 0.03f))
				{
					++NumMismatched;
				}
			}
		}
		TestEqual(FString::Printf(TEXT("Gradient %d vertex colours match the paint"), static_cast<int32>(Type)), NumMismatched, 0);
	}

	// Seen on 2026-12-24 in the fill of a held button: two stops at one position cut the inside, but the one-pixel edge
	// faded on for 14 pixels, a faint line below the empty part.
	FPrismPaint Hard;
	Hard.Type = EPrismFillType::LinearGradient;
	Hard.AngleDegrees = 90.f;
	const FLinearColor ClearWhite(1.f, 1.f, 1.f, 0.f);
	Hard.Stops.Add({ 0.f, FLinearColor::White });
	Hard.Stops.Add({ 0.6f, FLinearColor::White });
	Hard.Stops.Add({ 0.6f, ClearWhite });
	Hard.Stops.Add({ 1.f, ClearWhite });
	FPrismShapeDesc HardDesc;
	HardDesc.CornerRadii = FVector4f(6.f, 6.f, 6.f, 6.f);
	HardDesc.Fills.Add(Hard);
	FPrismShapeMesh HardMesh;
	Build(HardDesc, HardMesh);
	TestTrue(TEXT("Hard edge mesh is well formed"), IsWellFormed(HardMesh));
	float FarthestVisible = 0.f;
	for (const FPrismMeshSection& Section : HardMesh.GetSections())
	{
		for (int32 Index = 0; Index + 2 < Section.Indices.Num(); Index += 3)
		{
			const FPrismMeshVertex* Corners[] = { &Section.Vertices[Section.Indices[Index]], &Section.Vertices[Section.Indices[Index + 1]], &Section.Vertices[Section.Indices[Index + 2]] };
			if (Corners[0]->Color.A > 0.f || Corners[1]->Color.A > 0.f || Corners[2]->Color.A > 0.f)
			{
				FarthestVisible = FMath::Max(FarthestVisible, FMath::Max3(Corners[0]->Position.X, Corners[1]->Position.X, Corners[2]->Position.X));
			}
		}
	}
	TestEqual(TEXT("Nothing is drawn past a hard edge, the fringe included"), FarthestVisible, 60.f, 0.1f);
	return true;
}

namespace PrismShapeMeshTestsPrivate
{
	/** A colour as the screen shows it, in 8-bit sRGB steps. */
	FVector3f ToScreenSteps(const FLinearColor& Color)
	{
		const FColor Encoded = Color.ToFColorSRGB();
		return FVector3f(Encoded.R, Encoded.G, Encoded.B);
	}

	/**
	 * How far the mesh's colours are from the paint's between the vertices, the way the GPU draws them: each vertex
	 * colour is 8-bit sRGB, decoded to linear light and blended across its triangle. Returns the largest difference in
	 * 8-bit sRGB steps over a grid of sample points in the opaque interior; Skip leaves out points where the paint has
	 * no single colour.
	 */
	float MaxBlendError(const FPrismShapeMesh& Mesh, const FPrismPaint& Paint, FVector2f Size, float Step, TFunctionRef<bool(FVector2f)> Skip, FVector2f& OutWorstPoint)
	{
		const FPrismMeshSection& Section = Mesh.GetSections()[0];
		const auto Decode = [](const FPrismMeshVertex& Vertex) { return FLinearColor::FromSRGBColor(Vertex.Color.ToFColorSRGB()); };
		float Worst = 0.f;
		for (float Y = Step * 0.5f; Y < Size.Y; Y += Step)
		{
			for (float X = Step * 0.5f; X < Size.X; X += Step)
			{
				const FVector2f Point(X, Y);
				if (Skip(Point))
				{
					continue;
				}
				for (int32 Index = 0; Index + 2 < Section.Indices.Num(); Index += 3)
				{
					const FPrismMeshVertex& A = Section.Vertices[Section.Indices[Index]];
					const FPrismMeshVertex& B = Section.Vertices[Section.Indices[Index + 1]];
					const FPrismMeshVertex& C = Section.Vertices[Section.Indices[Index + 2]];
					const FVector2f AB = B.Position - A.Position;
					const FVector2f AC = C.Position - A.Position;
					const float Area = AB.X * AC.Y - AB.Y * AC.X;
					if (FMath::Abs(Area) < UE_KINDA_SMALL_NUMBER)
					{
						continue;
					}
					const FVector2f AP = Point - A.Position;
					const float V = (AP.X * AC.Y - AP.Y * AC.X) / Area;
					const float W = (AB.X * AP.Y - AB.Y * AP.X) / Area;
					const float U = 1.f - V - W;
					if (U < -1.e-4f || V < -1.e-4f || W < -1.e-4f)
					{
						continue;
					}
					// Only the opaque interior: the one-pixel fringe fades out on purpose.
					if (A.Color.A < 0.999f || B.Color.A < 0.999f || C.Color.A < 0.999f)
					{
						break;
					}
					const FLinearColor Blend = Decode(A) * U + Decode(B) * V + Decode(C) * W;
					const FVector3f Error = (ToScreenSteps(Blend) - ToScreenSteps(Paint.Evaluate(Point, Size))).GetAbs();
					const float PointError = FMath::Max3(Error.X, Error.Y, Error.Z);
					if (PointError > Worst)
					{
						Worst = PointError;
						OutWorstPoint = Point;
					}
					break;
				}
			}
		}
		return Worst;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshGradientOutsideTest, "PrismUI.Rendering.Mesh.GradientOutside", PrismTests::Flags)
bool FPrismMeshGradientOutsideTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	// Stops before 0 and after 1: every kind of gradient shows the part of the blend between them.
	for (const EPrismFillType Type : { EPrismFillType::LinearGradient, EPrismFillType::RadialGradient, EPrismFillType::AngularGradient })
	{
		FPrismShapeDesc Desc;
		FPrismPaint& Paint = Desc.Fills.AddDefaulted_GetRef();
		Paint.Type = Type;
		Paint.AngleDegrees = 90.f;
		Paint.bInterpolateInSRGB = false;
		Paint.Stops = { { -1.f, FLinearColor::Black }, { 2.f, FLinearColor::White } };
		FPrismShapeMesh Mesh;
		Build(Desc, Mesh);
		TestTrue(TEXT("Stops outside give a well formed mesh"), IsWellFormed(Mesh));
		float Darkest = 1.f;
		float Lightest = 0.f;
		int32 Wrong = 0;
		for (const FPrismMeshSection& Section : Mesh.GetSections())
		{
			for (const FPrismMeshVertex& Vertex : Section.Vertices)
			{
				Darkest = FMath::Min(Darkest, Vertex.Color.R);
				Lightest = FMath::Max(Lightest, Vertex.Color.R);
				const bool bSeam = Type == EPrismFillType::AngularGradient;
				Wrong += !bSeam && Vertex.Color.A > 0.f && FMath::Abs(Vertex.Color.R - Paint.Evaluate(Vertex.Position, FVector2f(100.f, 40.f)).R) > 0.01f ? 1 : 0;
			}
		}
		TestEqual(TEXT("Every point has the gradient's colour"), Wrong, 0);
		TestTrue(*FString::Printf(TEXT("The ends are never reached (%.3f to %.3f)"), Darkest, Lightest), Darkest > 0.32f && (Type == EPrismFillType::RadialGradient || Lightest < 0.68f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshGradientBlendTest, "PrismUI.Rendering.Mesh.GradientBlend", PrismTests::Flags)
bool FPrismMeshGradientBlendTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;
	// Seen by hand on 2026-12-10: radial gradients showed rectangles (a coarse grid of vertex colours) and angular ones
	// showed the edges of their slices near the centre. Between the vertices, the drawn colour must stay as close to the
	// paint as the linear gradient, which looks smooth and measured 5 steps on 2026-12-10 (its sRGB blend is pieced
	// together from straight segments).
	const FVector2f Size(300.f, 200.f);
	constexpr float MaxSteps = 6.f;
	constexpr float SampleStep = 5.f;
	constexpr float EdgeMargin = 2.f;

	for (const EPrismFillType Type : { EPrismFillType::LinearGradient, EPrismFillType::RadialGradient, EPrismFillType::AngularGradient })
	{
		for (const float PixelScale : { 1.f, 2.f })
		{
			FPrismPaint Paint;
			Paint.Type = Type;
			Paint.AngleDegrees = 30.f;
			Paint.Center = FVector2f(0.4f, 0.55f);
			Paint.Radius = FVector2f(0.6f, 0.45f);
			Paint.Stops.Add({ 0.f, FLinearColor::Red });
			Paint.Stops.Add({ 0.4f, FLinearColor::Green });
			Paint.Stops.Add({ 1.f, FLinearColor::Blue });

			FPrismShapeDesc Desc;
			Desc.Fills.Add(Paint);
			FPrismShapeMesh Mesh;
			Build(Desc, Mesh, PixelScale, Size);

			const FVector2f Center = Paint.Center * Size;
			const auto Skip = [&](FVector2f Point)
			{
				if (Point.X < EdgeMargin || Point.Y < EdgeMargin || Point.X > Size.X - EdgeMargin || Point.Y > Size.Y - EdgeMargin)
				{
					return true;
				}
				if (Type != EPrismFillType::AngularGradient)
				{
					return false;
				}
				// An angular gradient has no single colour at its centre, and jumps from its last colour to its first
				// on the seam.
				const float Distance = (Point - Center).Size();
				const float T = Paint.AngularT(Point, Size);
				return Distance < 3.f || FMath::Min(T, 1.f - T) * UE_TWO_PI * Distance < 2.f;
			};

			FVector2f WorstPoint = FVector2f::ZeroVector;
			const float Worst = MaxBlendError(Mesh, Paint, Size, SampleStep, Skip, WorstPoint);
			AddInfo(FString::Printf(TEXT("Gradient %d at scale %.0f: %d triangles, worst %.0f steps at (%.0f, %.0f)"),
				static_cast<int32>(Type), PixelScale, Mesh.GetNumTriangles(), Worst, WorstPoint.X, WorstPoint.Y));
			TestTrue(FString::Printf(TEXT("Gradient %d at scale %.0f stays within %.0f steps between its vertices"), static_cast<int32>(Type), PixelScale, MaxSteps), Worst <= MaxSteps);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshStrokeTest, "PrismUI.Rendering.Mesh.Stroke", PrismTests::Flags)
bool FPrismMeshStrokeTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	FPrismShapeMesh Mesh;

	FPrismShapeDesc Inside;
	Inside.CornerRadii = FVector4f(8.f, 8.f, 8.f, 8.f);
	Inside.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 2.f, FLinearColor::White));
	Build(Inside, Mesh);
	TestTrue(TEXT("Inside stroke mesh is well formed"), IsWellFormed(Mesh));
	TestTrue(TEXT("Inside stroke stays inside the shape"), BoundsNear(Mesh.ComputeVisibleBounds(), 0.f, 0.f, 100.f, 40.f, 0.75f));
	TestEqual(TEXT("Inside stroke needs no extra room"), Inside.ComputeOverflow().Left, 0.f, 0.001f);

	FPrismShapeDesc Outside = Inside;
	Outside.Strokes[0].Alignment = EPrismStrokeAlignment::Outside;
	Build(Outside, Mesh);
	TestTrue(TEXT("Outside stroke reaches two units beyond the shape"), BoundsNear(Mesh.ComputeVisibleBounds(), -2.f, -2.f, 102.f, 42.f, 0.75f));
	TestEqual(TEXT("Outside stroke overflow"), Outside.ComputeOverflow().Left, 2.f, 0.001f);

	FPrismShapeDesc Centered = Inside;
	Centered.Strokes[0].Alignment = EPrismStrokeAlignment::Center;
	Build(Centered, Mesh);
	TestTrue(TEXT("Centre stroke reaches one unit beyond the shape"), BoundsNear(Mesh.ComputeVisibleBounds(), -1.f, -1.f, 101.f, 41.f, 0.75f));
	TestEqual(TEXT("Centre stroke overflow"), Centered.ComputeOverflow().Top, 1.f, 0.001f);

	// A side with no width is not drawn: a bottom-only stroke leaves the top of the shape empty.
	FPrismShapeDesc BottomOnly;
	BottomOnly.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 0.f, FLinearColor::White));
	BottomOnly.Strokes[0].Widths = FMargin(0.f, 0.f, 0.f, 4.f);
	Build(BottomOnly, Mesh);
	TestTrue(TEXT("Bottom-only stroke is well formed"), IsWellFormed(Mesh));
	const FBox2f BottomBounds = Mesh.ComputeVisibleBounds();
	TestTrue(TEXT("Bottom-only stroke draws only at the bottom"), BottomBounds.bIsValid && BottomBounds.Min.Y > 35.f && BottomBounds.Max.Y < 40.75f);

	// Its ends are the shape's own edge: with a round corner as with a square one it covers what lies below its inner line.
	const auto AlphaAt = [&Mesh](FVector2f Point)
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
				if (FMath::Abs(Area) < 1.e-6f)
				{
					continue;
				}
				const float U = FVector2f::CrossProduct(B.Position - Point, C.Position - Point) / Area;
				const float V = FVector2f::CrossProduct(C.Position - Point, A.Position - Point) / Area;
				if (U >= 0.f && V >= 0.f && U + V <= 1.f)
				{
					Alpha += A.Color.A * U + B.Color.A * V + C.Color.A * (1.f - U - V);
				}
			}
		}
		return Alpha;
	};
	struct FOpenCase
	{
		const TCHAR* Name;
		FMargin Widths;
		bool bCut;
	};
	const FOpenCase OpenCases[] =
	{
		{ TEXT("Bottom"), FMargin(0.f, 0.f, 0.f, 12.f), false }, { TEXT("Bottom, as thick as the shape"), FMargin(0.f, 0.f, 0.f, 60.f), false },
		{ TEXT("Left and bottom"), FMargin(14.f, 0.f, 0.f, 12.f), false }, { TEXT("Top and bottom"), FMargin(0.f, 11.f, 0.f, 13.f), false },
		{ TEXT("All but the bottom"), FMargin(14.f, 12.f, 16.f, 0.f), false }, { TEXT("Bottom under cut corners"), FMargin(0.f, 0.f, 0.f, 12.f), true }
	};
	for (const FOpenCase& Case : OpenCases)
	{
		FPrismShapeDesc Open;
		Open.CornerRadii = FVector4f(8.f, 8.f, 8.f, 8.f);
		Open.bCutCorners = Case.bCut;
		Open.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 0.f, FLinearColor::White));
		Open.Strokes[0].Widths = Case.Widths;
		Build(Open, Mesh);
		FPrismShapeDesc Solid = MakeSolid(FLinearColor::White, 8.f);
		Solid.bCutCorners = Case.bCut;
		FPrismShapeMesh OpenMesh = Mesh;
		int32 Wrong = 0;
		for (float X = -1.63f; X < 102.f; X += 1.31f)
		{
			for (float Y = -1.57f; Y < 42.f; Y += 1.27f)
			{
				const float ToLine = FMath::Max(FMath::Max(Case.Widths.Left - X, Case.Widths.Top - Y), FMath::Max(Case.Widths.Right > 0.f ? X - 100.f + Case.Widths.Right : -100.f, Case.Widths.Bottom > 0.f ? Y - 40.f + Case.Widths.Bottom : -100.f));
				if (FMath::Abs(ToLine) < 0.75f)
				{
					continue;
				}
				Mesh = OpenMesh;
				const float Drawn = AlphaAt(FVector2f(X, Y));
				float Expected = 0.f;
				if (ToLine > 0.f)
				{
					Build(Solid, Mesh);
					Expected = AlphaAt(FVector2f(X, Y));
				}
				Wrong += FMath::Abs(Drawn - Expected) > 0.12f ? 1 : 0;
			}
		}
		TestEqual(*FString::Printf(TEXT("%s: the stroke is the part of the shape past its inner line, edges included"), Case.Name), Wrong, 0);
	}

	// Thinner than the corner is large it runs out where the side begins, without a gap on the way.
	BottomOnly.CornerRadii = FVector4f(12.f, 12.f, 12.f, 12.f);
	Build(BottomOnly, Mesh);
	bool bWhole = true;
	for (float Angle = 40.f; Angle <= 90.f; Angle += 5.f)
	{
		// In the middle between the shape's arc and the flatter one of the inner outline.
		const float Radians = FMath::DegreesToRadians(Angle);
		bWhole &= AlphaAt(FVector2f(12.01f - 12.f * FMath::Cos(Radians), 28.f + 10.f * FMath::Sin(Radians))) > 0.95f;
	}
	TestTrue(TEXT("A thin bottom stroke follows a round corner"), bWhole);

	// A hairline thinner than a pixel is drawn at reduced strength instead of disappearing.
	FPrismShapeDesc Hairline;
	Hairline.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 0.5f, FLinearColor::White));
	Build(Hairline, Mesh);
	float MaxAlpha = 0.f;
	for (const FPrismMeshSection& Section : Mesh.GetSections())
	{
		for (const FPrismMeshVertex& Vertex : Section.Vertices)
		{
			MaxAlpha = FMath::Max(MaxAlpha, Vertex.Color.A);
		}
	}
	TestEqual(TEXT("Half-pixel stroke is drawn at half strength"), MaxAlpha, 0.5f, 0.01f);

	// Per-side colours: the left edge is red, the right edge blue.
	FPrismShapeDesc PerSide;
	PerSide.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 4.f, FLinearColor::White));
	PerSide.Strokes[0].bPerSideColors = true;
	PerSide.Strokes[0].SideColors[0] = FLinearColor::Red;
	PerSide.Strokes[0].SideColors[1] = FLinearColor::Green;
	PerSide.Strokes[0].SideColors[2] = FLinearColor::Blue;
	PerSide.Strokes[0].SideColors[3] = FLinearColor::Yellow;
	Build(PerSide, Mesh);
	// Sides meet in a hard mitre: every vertex carries exactly one side's colour, never a blend of two.
	const FLinearColor SideColors[4] = { FLinearColor::Red, FLinearColor::Green, FLinearColor::Blue, FLinearColor::Yellow };
	bool bSeen[4] = { false, false, false, false };
	bool bOnlySideColors = Mesh.GetSections().Num() == 1;
	if (bOnlySideColors)
	{
		for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
		{
			bool bMatched = false;
			for (int32 Side = 0; Side < 4; ++Side)
			{
				if (PrismTests::SameRGB(Vertex.Color, SideColors[Side]))
				{
					bSeen[Side] = true;
					bMatched = true;
				}
			}
			bOnlySideColors &= bMatched;
		}
	}
	TestTrue(TEXT("Every vertex has one side's colour"), bOnlySideColors);
	TestTrue(TEXT("All four side colours are used"), bSeen[0] && bSeen[1] && bSeen[2] && bSeen[3]);

	// Fill and several strokes with no image share one section, and so one draw call.
	FPrismShapeDesc Layered = MakeSolid(FLinearColor(0.1f, 0.1f, 0.1f, 1.f), 8.f);
	Layered.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 1.f, FLinearColor::White));
	Layered.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Outside, 2.f, FLinearColor::Blue));
	Layered.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Outside, 6.f, FLinearColor(1.f, 1.f, 1.f, 0.3f)));
	Build(Layered, Mesh);
	TestEqual(TEXT("Fill plus three strokes is one section"), Mesh.GetSections().Num(), 1);
	TestTrue(TEXT("Layered mesh is well formed"), IsWellFormed(Mesh));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMeshShadowTest, "PrismUI.Rendering.Mesh.Shadow", PrismTests::Flags)
bool FPrismMeshShadowTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	FPrismShapeMesh Mesh;
	const PrismGeom::FRoundedRect Shape = PrismGeom::FRoundedRect::Make(TestSize, FVector4f(8.f, 8.f, 8.f, 8.f));

	FPrismShadowLayer Drop;
	Drop.Offset = FVector2f(0.f, 4.f);
	Drop.Blur = 8.f;
	Drop.Color = FLinearColor(0.f, 0.f, 0.f, 0.5f);

	// A drop shadow alone (no fill): it must not be drawn under the shape, so a translucent fill added later is not
	// darkened by its own shadow.
	FPrismShapeDesc ShadowOnly;
	ShadowOnly.CornerRadii = FVector4f(8.f, 8.f, 8.f, 8.f);
	ShadowOnly.Shadows.Add(Drop);
	Build(ShadowOnly, Mesh);
	TestTrue(TEXT("Drop shadow mesh is well formed"), IsWellFormed(Mesh));
	TestEqual(TEXT("Drop shadow is one section"), Mesh.GetSections().Num(), 1);

	bool bCutOut = true;
	for (const FPrismMeshSection& Section : Mesh.GetSections())
	{
		for (const FPrismMeshVertex& Vertex : Section.Vertices)
		{
			if (Vertex.Color.A >= PrismMeshBuild::MinVisibleAlpha && Shape.SignedDistance(Vertex.Position) < -0.75f)
			{
				bCutOut = false;
			}
		}
	}
	TestTrue(TEXT("Drop shadow is cut out under the shape"), bCutOut);

	const FBox2f DropBounds = Mesh.ComputeVisibleBounds();
	const FMargin Overflow = ShadowOnly.ComputeOverflow();
	TestTrue(TEXT("Shadow reaches below the shape"), DropBounds.Max.Y > 44.f);
	TestTrue(TEXT("Shadow stays within the reported overflow"),
		DropBounds.Min.X >= -Overflow.Left - 0.5f && DropBounds.Min.Y >= -Overflow.Top - 0.5f
		&& DropBounds.Max.X <= 100.f + Overflow.Right + 0.5f && DropBounds.Max.Y <= 40.f + Overflow.Bottom + 0.5f);

	// With the option on, the shadow is drawn under the shape too.
	FPrismShapeDesc ShadowBehind = ShadowOnly;
	ShadowBehind.bShadowsBehindTransparentFill = true;
	Build(ShadowBehind, Mesh);
	TestTrue(TEXT("Shadow-behind mesh is well formed"), IsWellFormed(Mesh));
	bool bDrawnUnder = false;
	for (const FPrismMeshVertex& Vertex : Mesh.GetSections()[0].Vertices)
	{
		bDrawnUnder |= Vertex.Color.A >= PrismMeshBuild::MinVisibleAlpha && Shape.SignedDistance(Vertex.Position) < -5.f;
	}
	TestTrue(TEXT("Shadow shows through when asked to"), bDrawnUnder);

	// An inner shadow never leaves the shape.
	FPrismShadowLayer Inner = Drop;
	Inner.bInner = true;
	FPrismShapeDesc InnerOnly = MakeSolid(FLinearColor::White, 8.f);
	InnerOnly.Fills.Reset();
	InnerOnly.Shadows.Add(Inner);
	Build(InnerOnly, Mesh);
	TestTrue(TEXT("Inner shadow mesh is well formed"), IsWellFormed(Mesh));
	const FBox2f InnerBounds = Mesh.ComputeVisibleBounds();
	TestTrue(TEXT("Inner shadow stays inside the shape"),
		InnerBounds.bIsValid && InnerBounds.Min.X >= -0.01f && InnerBounds.Min.Y >= -0.01f && InnerBounds.Max.X <= 100.01f && InnerBounds.Max.Y <= 40.01f);
	TestEqual(TEXT("Inner shadow needs no extra room"), InnerOnly.ComputeOverflow().Bottom, 0.f, 0.001f);

	// Several shadows, fill and stroke: still one section without a background blur.
	FPrismShapeDesc Full = MakeSolid(FLinearColor(0.2f, 0.2f, 0.2f, 1.f), 8.f);
	Full.Shadows.Add(Drop);
	Full.Shadows.Add(Inner);
	Full.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Inside, 1.f, FLinearColor::White));
	Build(Full, Mesh);
	TestEqual(TEXT("Shadows, fill and stroke are one section"), Mesh.GetSections().Num(), 1);
	TestTrue(TEXT("Full mesh is well formed"), IsWellFormed(Mesh));

	// A background blur has to be drawn between the drop shadows and the fill, so the mesh splits there.
	Full.BackgroundBlur = 10.f;
	Build(Full, Mesh);
	TestEqual(TEXT("Background blur splits the mesh in two"), Mesh.GetSections().Num(), 2);
	TestEqual(TEXT("Drop shadows are below the backdrop"), Mesh.NumSectionsBelowBackdrop, 1);

	// A hard shadow (no blur) under an opaque fill is just the shape again, offset.
	FPrismShapeDesc Hard = MakeSolid(FLinearColor::White, 8.f);
	FPrismShadowLayer HardShadow = Drop;
	HardShadow.Blur = 0.f;
	Hard.Shadows.Add(HardShadow);
	Build(Hard, Mesh);
	TestTrue(TEXT("Hard shadow mesh is well formed"), IsWellFormed(Mesh));
	TestTrue(TEXT("Hard shadow ends where the offset shape ends"), FMath::IsNearlyEqual(Mesh.ComputeVisibleBounds().Max.Y, 44.f, 0.75f));
	return true;
}

// The blur's corners follow the shape's at every strength. The engine blurs a smaller picture as the strength grows, and
// rounds the corners in that picture's pixels.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShapeBlurCornersTest, "PrismUI.Rendering.BackgroundBlurCorners", PrismTests::Flags)
bool FPrismShapeBlurCornersTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	const FVector2f Size(200.f, 100.f);
	const float Radius = 12.f;
	const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(1000.0, 1000.0));
	int32 LargestDownsample = 0;
	for (const float Scale : { 1.f, 3.f })
	{
		for (const float Blur : { 4.f, 20.f, 50.f, 80.f })
		{
			FPrismShapeDesc Desc = MakeSolid(FLinearColor::White, Radius);
			Desc.BackgroundBlur = Blur;
			FPrismShapePainter Painter;
			Painter.SetShape(Desc);
			FSlateWindowElementList Elements(Window);
			Painter.Paint(Elements, 0, FGeometry::MakeRoot(Size, FSlateLayoutTransform(Scale)), FLinearColor::White, ESlateDrawEffect::None);

			const auto& Blurs = Elements.GetUncachedDrawElements().Get<(uint8)EElementType::ET_PostProcessPass>();
			if (!TestEqual(TEXT("One blur is drawn"), Blurs.Num(), 1))
			{
				return false;
			}
			// The share of the picture's height that a corner takes is the shape's, whatever the picture's size.
			const float PictureHeight = Blurs[0].PostProcessData.W;
			TestEqual(*FString::Printf(TEXT("Corner at blur %.0f, scale %.0f"), Blur, Scale), Blurs[0].CornerRadius.X / PictureHeight, Radius / Size.Y, 0.005f);
			LargestDownsample = FMath::Max(LargestDownsample, Blurs[0].DownsampleAmount);
		}
	}
	TestEqual(TEXT("The strongest blur uses the smallest picture"), LargestDownsample, 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShapeDescLerpTest, "PrismUI.Rendering.Desc.Lerp", PrismTests::Flags)
bool FPrismShapeDescLerpTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	const FPrismShapeDesc A = MakeSolid(FLinearColor::Red, 4.f);
	FPrismShapeDesc B = MakeSolid(FLinearColor::Blue, 12.f);
	FPrismShadowLayer Shadow;
	Shadow.Color = FLinearColor(0.f, 0.f, 0.f, 0.4f);
	B.Shadows.Add(Shadow);
	B.Strokes.Add(MakeStroke(EPrismStrokeAlignment::Outside, 2.f, FLinearColor::White));

	FPrismShapeDesc Out;
	FPrismShapeDesc::Lerp(A, B, 0.f, Out);
	TestTrue(TEXT("Alpha 0 is the start"), Out == A);
	FPrismShapeDesc::Lerp(A, B, 1.f, Out);
	TestTrue(TEXT("Alpha 1 is the end"), Out == B);

	FPrismShapeDesc::Lerp(A, B, 0.5f, Out);
	TestEqual(TEXT("Radius is interpolated"), Out.CornerRadii.X, 8.f, 0.001f);
	TestTrue(TEXT("Fill colour is interpolated"), Out.Fills.Num() == 1 && PrismTests::NearlyEqual(Out.Fills[0].Color, FLinearColor(0.5f, 0.f, 0.5f, 1.f)));
	// A layer that exists on one side only fades in: same geometry, alpha on its way up.
	TestTrue(TEXT("A new shadow fades in"), Out.Shadows.Num() == 1 && FMath::IsNearlyEqual(Out.Shadows[0].Color.A, 0.2f, 0.001f));
	TestTrue(TEXT("A new stroke fades in at full width"), Out.Strokes.Num() == 1 && FMath::IsNearlyEqual(Out.Strokes[0].Paint.Color.A, 0.5f, 0.001f)
		&& FMath::IsNearlyEqual(Out.Strokes[0].Widths.Left, 2.f, 0.001f));

	// Fading from transparent must not pass through the transparent colour's RGB (usually black).
	const FPrismPaint Clear = FPrismPaint::MakeSolid(FLinearColor(0.f, 0.f, 0.f, 0.f));
	const FPrismPaint Red = FPrismPaint::MakeSolid(FLinearColor::Red);
	const FPrismPaint Mid = FPrismPaint::Lerp(Clear, Red, 0.5f);
	TestTrue(TEXT("Fade from transparent keeps the hue"), PrismTests::NearlyEqual(Mid.Color, FLinearColor(1.f, 0.f, 0.f, 0.5f)));

	// A solid colour blends smoothly into a gradient.
	FPrismPaint Gradient;
	Gradient.Type = EPrismFillType::LinearGradient;
	Gradient.Stops.Add({ 0.f, FLinearColor::Blue });
	Gradient.Stops.Add({ 1.f, FLinearColor::Green });
	const FPrismPaint Blend = FPrismPaint::Lerp(Red, Gradient, 0.5f);
	TestTrue(TEXT("Solid to gradient gives a gradient"), Blend.Type == EPrismFillType::LinearGradient && Blend.Stops.Num() == 2
		&& PrismTests::NearlyEqual(Blend.Stops[0].Color, FLinearColor(0.5f, 0.f, 0.5f, 1.f)));

	TestFalse(TEXT("A fully transparent description draws nothing"), MakeSolid(FLinearColor(1.f, 1.f, 1.f, 0.f), 0.f).HasAnythingToDraw());
	TestTrue(TEXT("An opaque fill is reported"), A.HasOpaqueFill());
	TestFalse(TEXT("A translucent fill is not opaque"), MakeSolid(FLinearColor(1.f, 1.f, 1.f, 0.5f), 0.f).HasOpaqueFill());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShapePainterCacheTest, "PrismUI.Rendering.Painter.Cache", PrismTests::Flags)
bool FPrismShapePainterCacheTest::RunTest(const FString& Parameters)
{
	using namespace PrismShapeMeshTestsPrivate;

	FPrismShapePainter Painter;
	const FPrismShapeDesc Desc = MakeSolid(FLinearColor::Red, 8.f);

	TestTrue(TEXT("A new shape is reported as a change"), Painter.SetShape(Desc));
	TestFalse(TEXT("The same shape is not a change"), Painter.SetShape(Desc));

	Painter.GetMesh(TestSize, 1.f);
	Painter.GetMesh(TestSize, 1.f);
	TestEqual(TEXT("Unchanged inputs build once"), Painter.GetBuildCount(), 1);

	// A hover animation that scales a widget a few percent should not rebuild its geometry every frame.
	Painter.GetMesh(TestSize, 1.04f);
	TestEqual(TEXT("A small scale change reuses the mesh"), Painter.GetBuildCount(), 1);

	Painter.GetMesh(TestSize, 2.f);
	TestEqual(TEXT("A large scale change rebuilds"), Painter.GetBuildCount(), 2);

	Painter.GetMesh(FVector2f(120.f, 40.f), 2.f);
	TestEqual(TEXT("A new size rebuilds"), Painter.GetBuildCount(), 3);

	TestTrue(TEXT("A different shape is a change"), Painter.SetShape(MakeSolid(FLinearColor::Blue, 8.f)));
	Painter.GetMesh(FVector2f(120.f, 40.f), 2.f);
	TestEqual(TEXT("A new shape rebuilds"), Painter.GetBuildCount(), 4);
	return true;
}

#endif
