#include "Core/PrismTypes.h"
#include "Engine/Texture2D.h"
#include "Rendering/PrismShapeMesh.h"
#include "Tests/PrismTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismNineSliceTestsPrivate
{
	/** A 64 x 32 image with a frame of 16 left, 8 top, 12 right and 8 bottom. */
	FPrismPaint MakePaint()
	{
		FSlateBrush Brush;
		Brush.ImageSize = FVector2f(64.f, 32.f);
		FPrismPaint Paint;
		Paint.Type = EPrismFillType::Image;
		Paint.Brush = MakeShared<FSlateBrush>(Brush);
		Paint.ImageFit = EPrismImageFit::NineSlice;
		Paint.Slice = FMargin(16.f, 8.f, 12.f, 8.f);
		return Paint;
	}

	void Build(const FPrismShapeDesc& Desc, FVector2f Size, FPrismShapeMesh& OutMesh)
	{
		FPrismShapeBuildParams Params;
		Params.Size = Size;
		FPrismShapeMeshBuilder::Build(Desc, Params, OutMesh);
	}

	/** Which place of the image, in its pixels, the mesh shows at a point, or (-1, -1) where it is not drawn. */
	FVector2f ImageAt(const FPrismShapeMesh& Mesh, FVector2f Point)
	{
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
				if (U >= -1.e-4f && V >= -1.e-4f && U + V <= 1.0001f)
				{
					return (A.UV * U + B.UV * V + C.UV * (1.f - U - V)) * FVector2f(64.f, 32.f);
				}
			}
		}
		return FVector2f(-1.f, -1.f);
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNineSliceTest, "PrismUI.Rendering.Mesh.NineSlice", PrismTests::Flags)
bool FPrismNineSliceTest::RunTest(const FString& Parameters)
{
	using namespace PrismNineSliceTestsPrivate;

	FPrismShapeDesc Desc;
	Desc.Fills.Add(MakePaint());
	FPrismShapeMesh Mesh;
	const auto Shows = [this, &Mesh](const TCHAR* What, FVector2f Point, FVector2f Expected)
	{
		const FVector2f Actual = ImageAt(Mesh, Point);
		TestTrue(FString::Printf(TEXT("%s: at %s it shows %s, expected %s"), What, *Point.ToString(), *Actual.ToString(), *Expected.ToString()), Actual.Equals(Expected, 0.02f));
	};

	// 200 x 100: the middle column is 172 wide for 36 of the image, the middle row 84 for 16.
	Build(Desc, FVector2f(200.f, 100.f), Mesh);
	Shows(TEXT("Top left corner, one to one"), FVector2f(5.f, 3.f), FVector2f(5.f, 3.f));
	Shows(TEXT("Top right corner"), FVector2f(195.f, 3.f), FVector2f(59.f, 3.f));
	Shows(TEXT("Bottom right corner"), FVector2f(190.f, 95.f), FVector2f(54.f, 27.f));
	Shows(TEXT("The top side stretches along itself only"), FVector2f(16.f + 86.f, 4.f), FVector2f(34.f, 4.f));
	Shows(TEXT("The left side too"), FVector2f(6.f, 8.f + 21.f), FVector2f(6.f, 12.f));
	Shows(TEXT("The middle stretches both ways"), FVector2f(16.f + 43.f, 50.f), FVector2f(25.f, 16.f));
	Shows(TEXT("The soft edge goes on where the inside ends"), FVector2f(102.f, 0.1f), FVector2f(34.f, 0.1f));
	TestTrue(TEXT("One texture, one section"), Mesh.GetSections().Num() == 1);

	// 14 wide for 28 of frame: every corner at half size, the height still has a middle.
	Build(Desc, FVector2f(14.f, 40.f), Mesh);
	Shows(TEXT("Too narrow: corners shrink"), FVector2f(4.f, 2.f), FVector2f(8.f, 4.f));
	Shows(TEXT("...in both directions alike"), FVector2f(11.f, 38.f), FVector2f(58.f, 28.f));
	Shows(TEXT("...and the rows between them stretch"), FVector2f(4.f, 20.f), FVector2f(8.f, 16.f));

	// A frame larger than the image.
	Desc.Fills[0].Slice = FMargin(64.f, 0.f, 64.f, 0.f);
	Build(Desc, FVector2f(100.f, 50.f), Mesh);
	Shows(TEXT("Margins larger than the image meet in its middle"), FVector2f(50.f, 25.f), FVector2f(32.f, 16.f));

	// Rounded, padded: still clipped to its area, corners measured from there.
	Desc.Fills[0] = MakePaint();
	Desc.Fills[0].Padding = FMargin(10.f);
	Desc.CornerRadii = FVector4f(24.f, 24.f, 24.f, 24.f);
	Build(Desc, FVector2f(200.f, 100.f), Mesh);
	Shows(TEXT("Outside the rounded corner nothing"), FVector2f(11.f, 11.f), FVector2f(-1.f, -1.f));
	Shows(TEXT("Padding moves the frame in"), FVector2f(20.f, 17.f), FVector2f(10.f, 7.f));

	// Every triangle, soft edge included, shows the place of the image that belongs there, whatever the outline does.
	const auto Expected = [](float Position, float Size, float Near, float Far, float Image)
	{
		const float Last = Size - Far;
		return Position < Near ? Position : Position > Last ? Image - (Size - Position) : Near + (Position - Near) * (Image - Near - Far) / (Last - Near);
	};
	Desc.Fills[0] = MakePaint();
	float Largest = 0.f;
	float LargestSolid = 0.f;
	for (float Radius = 0.f; Radius < 50.f; Radius += 0.75f)
	{
		for (const bool bCut : { false, true })
		{
			Desc.CornerRadii = FVector4f(Radius, Radius, Radius, Radius);
			Desc.bCutCorners = bCut;
			Build(Desc, FVector2f(200.f, 100.f), Mesh);
			FPrismShapeDesc Plain = Desc;
			Plain.Fills[0].ImageFit = EPrismImageFit::Stretch;
			FPrismShapeMesh PlainMesh;
			Build(Plain, FVector2f(200.f, 100.f), PlainMesh);
			LargestSolid = FMath::Max(LargestSolid, FMath::Abs(CoveredArea(Mesh) - CoveredArea(PlainMesh)));
			for (const FPrismMeshSection& Section : Mesh.GetSections())
			{
				for (int32 Index = 0; Index + 2 < Section.Indices.Num(); Index += 3)
				{
					const FPrismMeshVertex* Corners[3] = { &Section.Vertices[Section.Indices[Index]], &Section.Vertices[Section.Indices[Index + 1]], &Section.Vertices[Section.Indices[Index + 2]] };
					for (int32 Sample = 0; Sample < 4; ++Sample)
					{
						FVector2f Point = FVector2f::ZeroVector;
						FVector2f UV = FVector2f::ZeroVector;
						for (int32 Corner = 0; Corner < 3; ++Corner)
						{
							const float Weight = Sample == 3 ? 1.f / 3.f : Sample == Corner ? 0.9f : 0.05f;
							Point += Corners[Corner]->Position * Weight;
							UV += Corners[Corner]->UV * Weight;
						}
						const FVector2f Right(Expected(Point.X, 200.f, 16.f, 12.f, 64.f), Expected(Point.Y, 100.f, 8.f, 8.f, 32.f));
						Largest = FMath::Max(Largest, FVector2f::Distance(UV * FVector2f(64.f, 32.f), Right));
					}
				}
			}
		}
	}
	TestTrue(FString::Printf(TEXT("The image is in its place at every radius, round and cut (%.4f of its pixels off at most)"), Largest), Largest < 0.02f);
	TestTrue(FString::Printf(TEXT("It covers what a stretched image covers (%.4f apart at most)"), LargestSolid), LargestSolid < 0.05f);

	// From the details panel.
	FPrismFill Fill;
	Fill.Type = EPrismFillType::Image;
	Fill.Image.SetResourceObject(UTexture2D::CreateTransient(4, 4));
	Fill.ImageFit = EPrismImageFit::NineSlice;
	Fill.Slice = FMargin(4.f, -2.f, 4.f, 4.f);
	FPrismPaint Resolved;
	TestTrue(TEXT("Resolves"), Fill.Resolve(nullptr, Resolved));
	TestTrue(TEXT("The margins arrive, never below 0"), Resolved.ImageFit == EPrismImageFit::NineSlice && Resolved.Slice == FMargin(4.f, 0.f, 4.f, 4.f));
	FPrismPaint Other = Resolved;
	Other.Slice.Left = 5.f;
	TestTrue(TEXT("Another margin is another look, so a change redraws"), Other != Resolved);
	return true;
}

#endif
