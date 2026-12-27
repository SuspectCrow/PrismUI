#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAppendVector.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "PrismTextureBaker.h"
#include "Rendering/PrismNoise.h"
#include "Rendering/PrismTextMaterial.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismBakeTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/** Drawing tests need a renderer: under -nullrhi (Test.ps1 without -Render) the engine leaves them out of the list. */
	constexpr EAutomationTestFlags DrawFlags = Flags | EAutomationTestFlags::NonNullRHI;

	const TCHAR* const NoiseMaterialPath = TEXT("/PrismUI/Materials/M_PrismNoise.M_PrismNoise");

	uint8 EncodeSRGB(float Linear)
	{
		return FLinearColor(Linear, 0.f, 0.f, 1.f).ToFColor(/*bSRGB*/ true).R;
	}

	/** A UI material whose colour is (U, V, 0) at half opacity: shows orientation, gamma and alpha in one bake. */
	UMaterial* MakeUVMaterial()
	{
		UMaterial* Material = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);
		Material->MaterialDomain = MD_UI;
		Material->BlendMode = BLEND_Translucent;

		UMaterialExpressionTextureCoordinate* UV = NewObject<UMaterialExpressionTextureCoordinate>(Material);
		UMaterialExpressionConstant* Zero = NewObject<UMaterialExpressionConstant>(Material);
		UMaterialExpressionAppendVector* Color = NewObject<UMaterialExpressionAppendVector>(Material);
		UMaterialExpressionConstant* Opacity = NewObject<UMaterialExpressionConstant>(Material);
		Opacity->R = 0.5f;
		Color->A.Connect(0, UV);
		Color->B.Connect(0, Zero);
		for (UMaterialExpression* Expression : TArray<UMaterialExpression*>{ UV, Zero, Color, Opacity })
		{
			Expression->Material = Material;
			Material->GetExpressionCollection().AddExpression(Expression);
		}
		Material->GetEditorOnlyData()->EmissiveColor.Connect(0, Color);
		Material->GetEditorOnlyData()->Opacity.Connect(0, Opacity);
		Material->PostEditChange();
		return Material;
	}

	/** A noise instance drawn black to white, opaque, so the red channel is the noise value. */
	UMaterialInstanceDynamic* MakeNoise(UMaterialInterface* Parent, EPrismNoiseType Type, float Scale, float Octaves)
	{
		UMaterialInstanceDynamic* Noise = UMaterialInstanceDynamic::Create(Parent, GetTransientPackage());
		Noise->SetScalarParameterValue(TEXT("Type"), static_cast<float>(Type));
		Noise->SetScalarParameterValue(TEXT("Scale"), Scale);
		Noise->SetScalarParameterValue(TEXT("Octaves"), Octaves);
		Noise->SetScalarParameterValue(TEXT("Color Mode"), static_cast<float>(EPrismNoiseColorMode::TwoColors));
		Noise->SetVectorParameterValue(TEXT("Color A"), FLinearColor(0.f, 0.f, 0.f, 1.f));
		Noise->SetVectorParameterValue(TEXT("Color B"), FLinearColor(1.f, 1.f, 1.f, 1.f));
		return Noise;
	}

	/** Mean step between neighbours inside the tile and across its wrap-around edge, along X or Y. */
	void MeasureSteps(const TArray<FColor>& Pixels, int32 Size, bool bAlongX, double& OutInside, double& OutAcrossEdge)
	{
		const auto At = [&Pixels, Size, bAlongX](int32 Along, int32 Across)
		{
			return static_cast<double>(bAlongX ? Pixels[Across * Size + Along].R : Pixels[Along * Size + Across].R);
		};
		double Inside = 0.0;
		double Edge = 0.0;
		for (int32 Across = 0; Across < Size; ++Across)
		{
			for (int32 Along = 0; Along + 1 < Size; ++Along)
			{
				Inside += FMath::Abs(At(Along + 1, Across) - At(Along, Across));
			}
			Edge += FMath::Abs(At(0, Across) - At(Size - 1, Across));
		}
		OutInside = Inside / (Size * (Size - 1));
		OutAcrossEdge = Edge / Size;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakePixelsTest, "PrismUI.Bake.Pixels", PrismBakeTests::DrawFlags)

bool FPrismBakePixelsTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UMaterial> Material(PrismBakeTests::MakeUVMaterial());
	constexpr int32 Size = 8;
	TArray<FColor> Pixels;
	FString Error;
	if (!TestTrue(TEXT("The UV material bakes"), PrismTextureBaker::BakePixels(Material.Get(), Size, Pixels, Error)))
	{
		AddError(Error);
		return false;
	}
	TestEqual(TEXT("One pixel per texel"), Pixels.Num(), Size * Size);

	// Straight alpha, sRGB, row 0 at the top (V = 0), as the live material is drawn.
	for (const FIntPoint Texel : { FIntPoint(0, 0), FIntPoint(7, 0), FIntPoint(0, 7), FIntPoint(3, 5) })
	{
		const FColor& Pixel = Pixels[Texel.Y * Size + Texel.X];
		const uint8 ExpectedR = PrismBakeTests::EncodeSRGB((Texel.X + 0.5f) / Size);
		const uint8 ExpectedG = PrismBakeTests::EncodeSRGB((Texel.Y + 0.5f) / Size);
		const FString Where = FString::Printf(TEXT("texel %d,%d is %s"), Texel.X, Texel.Y, *Pixel.ToString());
		TestTrue(FString::Printf(TEXT("Red follows U, %s"), *Where), FMath::Abs(Pixel.R - ExpectedR) <= 2);
		TestTrue(FString::Printf(TEXT("Green follows V, %s"), *Where), FMath::Abs(Pixel.G - ExpectedG) <= 2);
		TestTrue(FString::Printf(TEXT("No blue, %s"), *Where), Pixel.B <= 1);
		TestTrue(FString::Printf(TEXT("Half opacity, %s"), *Where), FMath::Abs(Pixel.A - 128) <= 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakeTilingTest, "PrismUI.Bake.Tiling", PrismBakeTests::DrawFlags)

bool FPrismBakeTilingTest::RunTest(const FString& Parameters)
{
	UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, PrismBakeTests::NoiseMaterialPath);
	if (!TestNotNull(TEXT("M_PrismNoise exists"), Parent))
	{
		return false;
	}

	// White noise changes completely from one cell to the next, so a seam cannot be told apart; it wraps the same
	// cell index as the others. Simplex at scale 3 checks the rounding to an even period.
	struct FCase
	{
		EPrismNoiseType Type;
		float Scale;
		float Octaves;
	};
	const FCase Cases[] = {
		{ EPrismNoiseType::Value, 4.f, 2.f },
		{ EPrismNoiseType::Perlin, 4.f, 2.f },
		{ EPrismNoiseType::Simplex, 4.f, 2.f },
		{ EPrismNoiseType::Simplex, 3.f, 1.f },
		{ EPrismNoiseType::Worley, 4.f, 1.f },
		{ EPrismNoiseType::Spots, 4.f, 1.f },
	};

	constexpr int32 Size = 64;
	for (const FCase& Case : Cases)
	{
		const TStrongObjectPtr<UMaterialInstanceDynamic> Noise(PrismBakeTests::MakeNoise(Parent, Case.Type, Case.Scale, Case.Octaves));
		const FString Name = FString::Printf(TEXT("%s scale %g"), *UEnum::GetValueAsString(Case.Type), Case.Scale);
		TArray<FColor> Pixels;
		FString Error;
		const bool bBaked = PrismTextureBaker::BakePixels(Noise.Get(), Size, Pixels, Error);
		if (!TestTrue(FString::Printf(TEXT("%s bakes (%s)"), *Name, *Error), bBaked))
		{
			continue;
		}

		uint8 Lowest = MAX_uint8;
		uint8 Highest = 0;
		for (const FColor& Pixel : Pixels)
		{
			Lowest = FMath::Min(Lowest, Pixel.R);
			Highest = FMath::Max(Highest, Pixel.R);
		}
		TestTrue(FString::Printf(TEXT("%s varies (%d..%d), so the noise compiled"), *Name, Lowest, Highest), Highest - Lowest > 64);

		for (const bool bAlongX : { true, false })
		{
			double Inside = 0.0;
			double AcrossEdge = 0.0;
			PrismBakeTests::MeasureSteps(Pixels, Size, bAlongX, Inside, AcrossEdge);
			TestTrue(FString::Printf(TEXT("%s has no seam along %s (step %.1f inside, %.1f across the edge)"),
				*Name, bAlongX ? TEXT("X") : TEXT("Y"), Inside, AcrossEdge), AcrossEdge <= 3.0 * Inside + 3.0);
		}
	}

	// The same parameters give the same pixels: a bake can be made again.
	const TStrongObjectPtr<UMaterialInstanceDynamic> Perlin(PrismBakeTests::MakeNoise(Parent, EPrismNoiseType::Perlin, 4.f, 3.f));
	TArray<FColor> First;
	TArray<FColor> Second;
	FString Error;
	PrismTextureBaker::BakePixels(Perlin.Get(), 32, First, Error);
	PrismTextureBaker::BakePixels(Perlin.Get(), 32, Second, Error);
	TestTrue(TEXT("Baking twice gives the same pixels"), First.Num() == 32 * 32 && First == Second);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakeOffsetTest, "PrismUI.Bake.NoiseOffset", PrismBakeTests::DrawFlags)

bool FPrismBakeOffsetTest::RunTest(const FString& Parameters)
{
	UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr, PrismBakeTests::NoiseMaterialPath);
	if (!TestNotNull(TEXT("M_PrismNoise exists"), Parent))
	{
		return false;
	}

	// The noise repeats once across the tile, so an offset of a quarter tile is the same pixels moved right by a
	// quarter of the size, wrapping round.
	constexpr int32 Size = 32;
	constexpr int32 Shift = Size / 4;
	const TStrongObjectPtr<UMaterialInstanceDynamic> Plain(PrismBakeTests::MakeNoise(Parent, EPrismNoiseType::Perlin, 4.f, 2.f));
	const TStrongObjectPtr<UMaterialInstanceDynamic> Moved(PrismBakeTests::MakeNoise(Parent, EPrismNoiseType::Perlin, 4.f, 2.f));
	Moved->SetScalarParameterValue(TEXT("Offset X"), 0.25f);
	TArray<FColor> PlainPixels;
	TArray<FColor> MovedPixels;
	FString Error;
	if (!TestTrue(FString::Printf(TEXT("Both bake (%s)"), *Error), PrismTextureBaker::BakePixels(Plain.Get(), Size, PlainPixels, Error)
		&& PrismTextureBaker::BakePixels(Moved.Get(), Size, MovedPixels, Error)))
	{
		return false;
	}

	int32 Unchanged = 0;
	int32 Worst = 0;
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			const int32 MovedValue = MovedPixels[Y * Size + X].R;
			Unchanged += MovedValue == PlainPixels[Y * Size + X].R ? 1 : 0;
			Worst = FMath::Max(Worst, FMath::Abs(MovedValue - PlainPixels[Y * Size + (X - Shift + Size) % Size].R));
		}
	}
	TestTrue(FString::Printf(TEXT("The offset moves the noise (%d of %d pixels unchanged)"), Unchanged, Size * Size), Unchanged < Size * Size / 4);
	TestTrue(FString::Printf(TEXT("...right by a quarter of the tile (largest difference %d)"), Worst), Worst <= 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakeTextGradientTest, "PrismUI.Bake.TextGradient", PrismBakeTests::DrawFlags)

bool FPrismBakeTextGradientTest::RunTest(const FString& Parameters)
{
	UMaterialInterface* Gradient = LoadObject<UMaterialInterface>(nullptr, TEXT("/PrismUI/Materials/M_PrismTextGradient.M_PrismTextGradient"));
	if (!TestNotNull(TEXT("M_PrismTextGradient exists"), Gradient))
	{
		return false;
	}

	// The defaults: FFE7A0 at the top to C98A1E at the bottom, mixed in sRGB as Figma does. A baked pixel at row Y
	// is the text's V at the centre of that row.
	const FColor Top(0xFF, 0xE7, 0xA0);
	const FColor Bottom(0xC9, 0x8A, 0x1E);
	const auto Expected = [&Top, &Bottom](float T)
	{
		return FColor(
			static_cast<uint8>(FMath::RoundToInt32(FMath::Lerp<float>(Top.R, Bottom.R, T))),
			static_cast<uint8>(FMath::RoundToInt32(FMath::Lerp<float>(Top.G, Bottom.G, T))),
			static_cast<uint8>(FMath::RoundToInt32(FMath::Lerp<float>(Top.B, Bottom.B, T))));
	};
	const auto Near = [](const FColor& A, const FColor& B)
	{
		return FMath::Abs(A.R - B.R) <= 2 && FMath::Abs(A.G - B.G) <= 2 && FMath::Abs(A.B - B.B) <= 2 && A.A == 255;
	};

	constexpr int32 Size = 16;
	TArray<FColor> Pixels;
	FString Error;
	if (!TestTrue(FString::Printf(TEXT("The gradient bakes (%s)"), *Error), PrismTextureBaker::BakePixels(Gradient, Size, Pixels, Error)))
	{
		return false;
	}
	for (const int32 Row : { 0, 7, 15 })
	{
		const FColor Want = Expected((Row + 0.5f) / Size);
		const FColor& Left = Pixels[Row * Size];
		const FColor& Right = Pixels[Row * Size + Size - 1];
		TestTrue(FString::Printf(TEXT("Angle 180 runs top to bottom, mixed in sRGB: row %d is %s, %s (expected %s)"),
			Row, *Left.ToString(), *Right.ToString(), *Want.ToString()), Near(Left, Want) && Near(Right, Want));
	}

	// 90 degrees runs left to right.
	const TStrongObjectPtr<UMaterialInstanceDynamic> Sideways(UMaterialInstanceDynamic::Create(Gradient, GetTransientPackage()));
	Sideways->SetScalarParameterValue(TEXT("Angle"), 90.f);
	if (TestTrue(FString::Printf(TEXT("The turned gradient bakes (%s)"), *Error), PrismTextureBaker::BakePixels(Sideways.Get(), Size, Pixels, Error)))
	{
		for (const int32 Column : { 0, 15 })
		{
			const FColor Want = Expected((Column + 0.5f) / Size);
			const FColor& Upper = Pixels[Column];
			const FColor& Lower = Pixels[(Size - 1) * Size + Column];
			TestTrue(FString::Printf(TEXT("Angle 90 runs left to right: column %d is %s, %s (expected %s)"),
				Column, *Upper.ToString(), *Lower.ToString(), *Want.ToString()), Near(Upper, Want) && Near(Lower, Want));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakeTextImageTest, "PrismUI.Bake.TextImage", PrismBakeTests::DrawFlags)

bool FPrismBakeTextImageTest::RunTest(const FString& Parameters)
{
	UMaterialInterface* Image = LoadObject<UMaterialInterface>(nullptr, TEXT("/PrismUI/Materials/M_PrismTextImage.M_PrismTextImage"));
	if (!TestNotNull(TEXT("M_PrismTextImage exists"), Image))
	{
		return false;
	}

	// The default image is white stripes on transparent, so the alpha channel shows where the image is.
	constexpr int32 Size = 64;
	const auto MakeTiled = [Image](float TileSize)
	{
		UMaterialInstanceDynamic* Tiled = UMaterialInstanceDynamic::Create(Image, GetTransientPackage());
		Tiled->SetScalarParameterValue(TEXT("Mode"), static_cast<float>(EPrismTextImageMode::Tile));
		Tiled->SetScalarParameterValue(TEXT("Tile Width"), TileSize);
		Tiled->SetScalarParameterValue(TEXT("Tile Height"), TileSize);
		return Tiled;
	};
	const TStrongObjectPtr<UMaterialInstanceDynamic> WholeTile(MakeTiled(static_cast<float>(Size)));
	const TStrongObjectPtr<UMaterialInstanceDynamic> SmallTile(MakeTiled(21.f));

	TArray<FColor> Stretched;
	TArray<FColor> Whole;
	TArray<FColor> Small;
	FString Error;
	if (!TestTrue(FString::Printf(TEXT("All three bake (%s)"), *Error), PrismTextureBaker::BakePixels(Image, Size, Stretched, Error)
		&& PrismTextureBaker::BakePixels(WholeTile.Get(), Size, Whole, Error)
		&& PrismTextureBaker::BakePixels(SmallTile.Get(), Size, Small, Error)))
	{
		return false;
	}

	uint8 Lowest = MAX_uint8;
	uint8 Highest = 0;
	int32 WorstWhole = 0;
	for (int32 Index = 0; Index < Size * Size; ++Index)
	{
		Lowest = FMath::Min(Lowest, Stretched[Index].A);
		Highest = FMath::Max(Highest, Stretched[Index].A);
		WorstWhole = FMath::Max(WorstWhole, FMath::Abs(Stretched[Index].A - Whole[Index].A));
	}
	TestTrue(FString::Printf(TEXT("Stretch shows the image (alpha %d..%d)"), Lowest, Highest), Highest - Lowest > 128);
	TestTrue(FString::Printf(TEXT("A tile the size of the area matches Stretch, so Tile counts screen pixels from the same corner (largest difference %d)"),
		WorstWhole), WorstWhole <= 2);

	// A 21-pixel tile repeats every 21 pixels; the stretched image does not.
	int32 WorstSmall = 0;
	int32 WorstStretched = 0;
	for (int32 Y = 0; Y + 21 < Size; ++Y)
	{
		for (int32 X = 0; X + 21 < Size; ++X)
		{
			WorstSmall = FMath::Max(WorstSmall, FMath::Abs(Small[Y * Size + X].A - Small[(Y + 21) * Size + X + 21].A));
			WorstStretched = FMath::Max(WorstStretched, FMath::Abs(Stretched[Y * Size + X].A - Stretched[(Y + 21) * Size + X + 21].A));
		}
	}
	TestTrue(FString::Printf(TEXT("Tile 21 repeats every 21 pixels (largest difference %d)"), WorstSmall), WorstSmall <= 2);
	TestTrue(FString::Printf(TEXT("...which Stretch does not (largest difference %d)"), WorstStretched), WorstStretched > 64);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakeRefusesTest, "PrismUI.Bake.Refuses", PrismBakeTests::Flags)

bool FPrismBakeRefusesTest::RunTest(const FString& Parameters)
{
	TArray<FColor> Pixels;
	FString Error;
	TestFalse(TEXT("No material"), PrismTextureBaker::BakePixels(nullptr, 64, Pixels, Error));

	UMaterialInterface* Surface = UMaterial::GetDefaultMaterial(MD_Surface);
	TestFalse(TEXT("A surface material is refused"), PrismTextureBaker::BakePixels(Surface, 64, Pixels, Error));
	TestTrue(FString::Printf(TEXT("The reason names the domain: %s"), *Error), Error.Contains(TEXT("User Interface")));

	UMaterialInterface* Noise = LoadObject<UMaterialInterface>(nullptr, PrismBakeTests::NoiseMaterialPath);
	if (TestNotNull(TEXT("M_PrismNoise exists"), Noise))
	{
		TestFalse(TEXT("Size 0 is refused"), PrismTextureBaker::BakePixels(Noise, 0, Pixels, Error));
		TestFalse(TEXT("A size over the limit is refused"), PrismTextureBaker::BakePixels(Noise, PrismTextureBaker::MaxSize + 1, Pixels, Error));
	}
	TestTrue(TEXT("Nothing is returned on failure"), Pixels.IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBakeAssetTest, "PrismUI.Bake.Asset", PrismBakeTests::Flags)

bool FPrismBakeAssetTest::RunTest(const FString& Parameters)
{
	UMaterialInterface* Noise = LoadObject<UMaterialInterface>(nullptr, PrismBakeTests::NoiseMaterialPath);
	if (TestNotNull(TEXT("M_PrismNoise exists"), Noise))
	{
		TestEqual(TEXT("M_ is dropped, T_ and the size added"), PrismTextureBaker::MakeTextureName(*Noise, 256), FString(TEXT("T_PrismNoise_256")));
	}
	const TStrongObjectPtr<UMaterialInstanceDynamic> Instance(UMaterialInstanceDynamic::Create(Noise, GetTransientPackage(), TEXT("MI_Grain")));
	TestEqual(TEXT("MI_ is dropped"), PrismTextureBaker::MakeTextureName(*Instance, 128), FString(TEXT("T_Grain_128")));

	constexpr int32 Size = 4;
	TArray<FColor> Pixels;
	Pixels.Init(FColor(10, 20, 30, 40), Size * Size);
	// In memory only: never saved, and thrown away at the end.
	const FString Folder = TEXT("/Game/PrismUITests/Bake");
	FString Error;

	UTexture2D* First = PrismTextureBaker::CreateTexture(Pixels, Size, Folder, TEXT("T_Test_4"), Error);
	UTexture2D* Second = PrismTextureBaker::CreateTexture(Pixels, Size, Folder, TEXT("T_Test_4"), Error);
	if (TestNotNull(FString::Printf(TEXT("A texture is made (%s)"), *Error), First) && TestNotNull(TEXT("A second one is made"), Second))
	{
		TestEqual(TEXT("The first keeps the name"), First->GetName(), FString(TEXT("T_Test_4")));
		TestEqual(TEXT("The second gets a new name instead of replacing the first"), Second->GetName(), FString(TEXT("T_Test_4_2")));
		TestTrue(TEXT("Same folder"), Second->GetPathName().StartsWith(Folder));
		TestEqual(TEXT("Size"), First->Source.GetSizeX(), int64(Size));
		TestTrue(TEXT("sRGB"), First->SRGB);
		TestTrue(TEXT("UI group"), First->LODGroup == TEXTUREGROUP_UI);
		TestTrue(TEXT("No mips"), First->MipGenSettings == TMGS_NoMipmaps);
		TestTrue(TEXT("Uncompressed"), First->CompressionSettings == TC_EditorIcon);
		TestTrue(TEXT("Repeats on both axes"), First->AddressX == TA_Wrap && First->AddressY == TA_Wrap);
	}

	TestNull(TEXT("A wrong pixel count is refused"), PrismTextureBaker::CreateTexture(Pixels, Size + 1, Folder, TEXT("T_Wrong"), Error));

	for (UTexture2D* Texture : { First, Second })
	{
		if (Texture)
		{
			Texture->ClearFlags(RF_Public | RF_Standalone);
			Texture->MarkAsGarbage();
			Texture->GetOutermost()->MarkAsGarbage();
		}
	}
	return true;
}

#endif
