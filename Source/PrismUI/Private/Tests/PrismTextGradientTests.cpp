#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/PrismGradientRamp.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismTextBlock.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismTextStyle.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTextDrawTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextGradientTestsPrivate
{
	/** Red, green from 0.4, blue: three stops not evenly spaced, so a wrong position shows. */
	FPrismGradient ThreeStops(EPrismGradientType Type, bool bBlendLikeFigma = true)
	{
		FPrismGradient Gradient;
		Gradient.Type = Type;
		Gradient.Stops = { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Red)), FPrismGradientStop(0.4f, FPrismColor(FLinearColor::Green)),
			FPrismGradientStop(1.f, FPrismColor(FLinearColor::Blue)) };
		Gradient.bBlendLikeFigma = bBlendLikeFigma;
		return Gradient;
	}

	FPrismPaint Resolve(const FPrismGradient& Gradient, const UPrismTheme* Theme = nullptr)
	{
		FPrismPaint Paint;
		Gradient.Resolve(Theme, Paint);
		return Paint;
	}

	/** The text's own block: the root of a Prism Text without shadows or alignment. */
	TSharedPtr<SPrismTextBlock> TextBlockOf(const TSharedRef<SWidget>& Root)
	{
		return Root->GetType() == FName(TEXT("SPrismTextBlock")) ? StaticCastSharedRef<SPrismTextBlock>(Root) : TSharedPtr<SPrismTextBlock>();
	}

	/** The largest difference of one channel, in steps of 8-bit sRGB. */
	int32 Steps(const FColor& A, const FColor& B)
	{
		return FMath::Max3(FMath::Abs(A.R - B.R), FMath::Abs(A.G - B.G), FMath::Abs(A.B - B.B));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientRampTest, "PrismUI.Text.Gradient.Ramp", PrismTests::Flags)
bool FPrismTextGradientRampTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextGradientTestsPrivate;
	constexpr int32 Width = PrismGradientRamp::Width;

	// Each texel is the gradient at its place, as a shape's vertex colours are: 8-bit sRGB, both blends.
	for (const bool bSrgb : { true, false })
	{
		const FPrismPaint Paint = Resolve(ThreeStops(EPrismGradientType::Linear, bSrgb));
		TArray<FColor> Texels;
		PrismGradientRamp::Bake(Paint, Texels);
		if (!TestEqual(TEXT("A ramp has its width in texels"), Texels.Num(), Width))
		{
			return false;
		}
		int32 Wrong = 0;
		for (int32 Index = 0; Index < Width; ++Index)
		{
			Wrong += Texels[Index] != Paint.EvaluateStops(static_cast<float>(Index) / (Width - 1)).ToFColorSRGB() ? 1 : 0;
		}
		TestEqual(FString::Printf(TEXT("Blend in sRGB %d: every texel is the gradient at its place"), bSrgb), Wrong, 0);
		TestTrue(TEXT("The first texel is the first stop"), Texels[0] == FColor::Red);
		TestTrue(TEXT("The last texel is the last stop"), Texels.Last() == FColor::Blue);
	}

	// Two stops at one place: a hard edge between two neighbouring texels.
	FPrismGradient Hard;
	Hard.Stops = { FPrismGradientStop(0.f, FPrismColor(FLinearColor::White)), FPrismGradientStop(0.5f, FPrismColor(FLinearColor::White)),
		FPrismGradientStop(0.5f, FPrismColor(FLinearColor::Black)), FPrismGradientStop(1.f, FPrismColor(FLinearColor::Black)) };
	TArray<FColor> Texels;
	PrismGradientRamp::Bake(Resolve(Hard), Texels);
	TestTrue(TEXT("Hard edge: white up to the middle"), Texels[Width / 2 - 1] == FColor::White);
	TestTrue(TEXT("Hard edge: black from the middle"), Texels[Width / 2] == FColor::Black);

	// Opacity is the texels' alpha.
	FPrismGradient Faded = Hard;
	Faded.Stops = { FPrismGradientStop(0.f, FPrismColor(FLinearColor(1.f, 1.f, 1.f, 0.f))), FPrismGradientStop(1.f, FPrismColor(FLinearColor::White)) };
	PrismGradientRamp::Bake(Resolve(Faded), Texels);
	TestEqual(TEXT("A transparent stop: alpha 0 at its end"), static_cast<int32>(Texels[0].A), 0);
	TestEqual(TEXT("...and 255 at the opaque one"), static_cast<int32>(Texels.Last().A), 255);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientRampCacheTest, "PrismUI.Text.Gradient.RampCache", PrismTests::Flags)
bool FPrismTextGradientRampCacheTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextGradientTestsPrivate;

	const FPrismPaint Paint = Resolve(ThreeStops(EPrismGradientType::Linear));
	UTexture2D* Ramp = PrismGradientRamp::FindOrMake(Paint);
	if (!TestNotNull(TEXT("A ramp is made"), Ramp))
	{
		return false;
	}
	TestTrue(TEXT("Width x 1, sRGB, bilinear, clamped"), Ramp->GetSizeX() == PrismGradientRamp::Width && Ramp->GetSizeY() == 1 && Ramp->SRGB
		&& Ramp->Filter == TF_Bilinear && Ramp->AddressX == TA_Clamp);
	TestTrue(TEXT("The same colours share it"), PrismGradientRamp::FindOrMake(Paint) == Ramp);

	// Only the colours count: a radial gradient with the same stops reads the same ramp.
	TestTrue(TEXT("The same stops in another shape share it"), PrismGradientRamp::FindOrMake(Resolve(ThreeStops(EPrismGradientType::Radial))) == Ramp);
	TestTrue(TEXT("Another blend has its own"), PrismGradientRamp::FindOrMake(Resolve(ThreeStops(EPrismGradientType::Linear, false))) != Ramp);
	FPrismGradient Other = ThreeStops(EPrismGradientType::Linear);
	Other.Stops[1].Color = FPrismColor(FLinearColor::Yellow);
	TestTrue(TEXT("Other colours have their own"), PrismGradientRamp::FindOrMake(Resolve(Other)) != Ramp);

	// Nothing here keeps a ramp: once nothing draws with it, it goes, and the next request makes it again.
	const TWeakObjectPtr<UTexture2D> Weak(Ramp);
	Ramp = nullptr;
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	TestFalse(TEXT("A ramp nothing uses is collected"), Weak.IsValid());
	TestNotNull(TEXT("...and made again when asked for"), PrismGradientRamp::FindOrMake(Paint));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientModeTest, "PrismUI.Text.Gradient.Mode", PrismTests::Flags)
bool FPrismTextGradientModeTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextGradientTestsPrivate;

	UMaterialInterface* RampMaterial = PrismGradientRamp::GetTextMaterial();
	UMaterialInterface* EffectMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/PrismUI/Materials/M_PrismTextGradient.M_PrismTextGradient"));
	if (!TestNotNull(TEXT("M_PrismTextGradientRamp exists"), RampMaterial) || !TestNotNull(TEXT("M_PrismTextGradient exists"), EffectMaterial))
	{
		return false;
	}

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetText(FText::FromString(TEXT("Gradient")));
	FPrismTextEffects Effects;
	Effects.Material = EffectMaterial;
	Text->SetEffects(Effects);
	const TSharedPtr<SPrismTextBlock> Block = TextBlockOf(Text->TakeWidget());
	if (!TestTrue(TEXT("A Prism Text draws with its own text block"), Block.IsValid()))
	{
		return false;
	}
	TestNull(TEXT("Theme mode: no gradient material"), Text->GetGradientMaterial());
	TestTrue(TEXT("...and the effects' material on the letters"), Text->GetFont().FontMaterial == EffectMaterial);

	// Gradient: the text's own material, the ramp of its colours resolved in its theme, white letters, and the box.
	FPrismGradient Gradient = ThreeStops(EPrismGradientType::Angular);
	Gradient.Stops[1].Color = FPrismColor(FName(TEXT("Error")));
	Gradient.Angle = 30.f;
	Text->SetTextGradient(Gradient);
	UMaterialInstanceDynamic* Material = Text->GetGradientMaterial();
	if (!TestNotNull(TEXT("Set Text Gradient makes the gradient material"), Material))
	{
		return false;
	}
	const UPrismTheme* Dark = FPrismThemeRegistry::ResolveTheme(Text);
	TestTrue(TEXT("Its parent is the text gradient material"), Material->GetMaterial() == RampMaterial->GetMaterial());
	TestTrue(TEXT("It takes the place of the effects' material"), Text->GetFont().FontMaterial == Material);
	TestTrue(TEXT("The letters are white, so the gradient shows as it is"), Text->GetColorAndOpacity().GetSpecifiedColor() == FLinearColor::White);
	TestTrue(TEXT("The text block gives it the box"), Block->GetBoxMaterial() == Material);
	TestTrue(TEXT("Its ramp holds the colours in the text's theme"), Material->K2_GetTextureParameterValue(TEXT("Ramp")) == PrismGradientRamp::FindOrMake(Resolve(Gradient, Dark)));
	TestEqual(TEXT("Type 2 is angular"), Material->K2_GetScalarParameterValue(TEXT("Type")), 2.f);
	TestEqual(TEXT("The angle reaches it"), Material->K2_GetScalarParameterValue(TEXT("Angle")), 30.f);
	TestEqual(TEXT("Ramp Width is the ramp's"), Material->K2_GetScalarParameterValue(TEXT("Ramp Width")), static_cast<float>(PrismGradientRamp::Width));

	// A token stop follows the theme: another ramp, the same material.
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	Text->SetThemeOverride(Light);
	TestTrue(TEXT("Another theme, the ramp of its colours"), Material->K2_GetTextureParameterValue(TEXT("Ramp")) == PrismGradientRamp::FindOrMake(Resolve(Gradient, Light)));
	TestTrue(TEXT("...in the same material"), Text->GetGradientMaterial() == Material);
	Text->SetThemeOverride(nullptr);

	// Back to the theme's colour: the effects' material again, and the box is no longer given.
	Text->SetColorMode(EPrismTextColorMode::Theme);
	const FSlateColor ThemeColor = Text->GetColorAndOpacity();
	TestTrue(TEXT("Theme mode again: the effects' material"), Text->GetFont().FontMaterial == EffectMaterial);
	TestNull(TEXT("...and the text block gives no box"), Block->GetBoxMaterial());

	// A gradient without stops cannot be drawn: the theme's colour stays.
	FPrismGradient Empty;
	Empty.Stops.Reset();
	Text->SetTextGradient(Empty);
	TestTrue(TEXT("No stops: the effects' material, not the gradient"), Text->GetFont().FontMaterial == EffectMaterial);
	TestTrue(TEXT("No stops: the theme's colour, as in Theme mode"), Text->GetColorAndOpacity() == ThemeColor);

	// A Text Style's gradient is used in its place.
	const TStrongObjectPtr<UPrismTextStyle> Style(NewObject<UPrismTextStyle>(GetTransientPackage()));
	Style->ColorMode = EPrismTextColorMode::Gradient;
	Style->TextGradient = ThreeStops(EPrismGradientType::Radial);
	Text->SetStyle(Style.Get());
	TestTrue(TEXT("Text Style: its gradient is drawn"), Text->GetFont().FontMaterial == Material && Block->GetBoxMaterial() == Material);
	TestEqual(TEXT("Text Style: type 1 is radial"), Material->K2_GetScalarParameterValue(TEXT("Type")), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientPresetTest, "PrismUI.Text.Gradient.Preset", PrismTests::Flags)
bool FPrismTextGradientPresetTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextGradientTestsPrivate;
	const TStrongObjectPtr<UPrismGradientPreset> Preset(NewObject<UPrismGradientPreset>(GetTransientPackage()));
	TestEqual(TEXT("A new preset is black to white"), Preset->Stops.Num(), 2);
	Preset->Stops = ThreeStops(EPrismGradientType::Linear).Stops;
	Preset->bBlendLikeFigma = false;

	// A preset gives its colours and its blend; the shape stays the gradient's own.
	FPrismGradient Gradient;
	Gradient.Type = EPrismGradientType::Radial;
	Gradient.Preset = Preset.Get();
	const FPrismPaint Paint = Resolve(Gradient);
	const FPrismPaint Expected = Resolve(ThreeStops(EPrismGradientType::Radial, false));
	TestEqual(TEXT("Text gradient: the preset's stops"), Paint.Stops.Num(), 3);
	TestTrue(TEXT("...its colours"), Paint.EvaluateStops(0.3f).Equals(Expected.EvaluateStops(0.3f)));
	TestFalse(TEXT("...and its blend"), Paint.bInterpolateInSRGB);
	TestTrue(TEXT("...in the gradient's own shape"), Paint.Type == EPrismFillType::RadialGradient);

	FPrismFill Fill;
	Fill.Type = EPrismFillType::AngularGradient;
	Fill.Stops = { FPrismGradientStop(0.f, FPrismColor(FLinearColor::White)) };
	Fill.Preset = Preset.Get();
	FPrismPaint FillPaint;
	TestTrue(TEXT("A fill with a preset is drawn"), Fill.Resolve(nullptr, FillPaint));
	TestEqual(TEXT("Fill: the preset's stops"), FillPaint.Stops.Num(), 3);
	TestFalse(TEXT("Fill: its blend"), FillPaint.bInterpolateInSRGB);
	TestTrue(TEXT("Fill: its own shape"), FillPaint.Type == EPrismFillType::AngularGradient);

	// A preset without stops draws nothing, as a gradient without stops.
	const TArray<FPrismGradientStop> Kept = Preset->Stops;
	Preset->Stops.Reset();
	FPrismPaint Unused;
	TestFalse(TEXT("A preset without stops: no text gradient"), Gradient.Resolve(nullptr, Unused));
	TestFalse(TEXT("A preset without stops: no gradient fill"), Fill.Resolve(nullptr, Unused));
	Preset->Stops = Kept;

	// A text draws the preset's colours, and an edit of the preset reaches it as an edit of a style asset does.
	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetText(FText::FromString(TEXT("Preset")));
	Text->TakeWidget();
	Text->SetTextGradient(Gradient);
	UMaterialInstanceDynamic* Material = Text->GetGradientMaterial();
	if (!TestNotNull(TEXT("A text gradient with a preset is drawn"), Material))
	{
		return false;
	}
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Text);
	TestTrue(TEXT("Its ramp holds the preset's colours"), Material->K2_GetTextureParameterValue(TEXT("Ramp")) == PrismGradientRamp::FindOrMake(Resolve(Gradient, Theme)));
#if WITH_EDITOR
	Preset->Stops[1].Color = FPrismColor(FLinearColor::Yellow);
	FPropertyChangedEvent Event(FindFProperty<FProperty>(UPrismGradientPreset::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, Stops)));
	Preset->PostEditChangeProperty(Event);
	TestTrue(TEXT("After an edit of the preset, the ramp of its new colours"),
		Material->K2_GetTextureParameterValue(TEXT("Ramp")) == PrismGradientRamp::FindOrMake(Resolve(Gradient, Theme)));
#endif
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientBoxMappingTest, "PrismUI.Text.Gradient.BoxMapping", PrismTests::Flags)
bool FPrismTextGradientBoxMappingTest::RunTest(const FString& Parameters)
{
	// A text moved, at DPI scale 2, moved again and turned: every screen point maps back to its place in the box.
	const FVector2f Size(200.f, 50.f);
	const FGeometry Root = FGeometry::MakeRoot(FVector2f(800.f, 600.f), FSlateLayoutTransform(2.f, FVector2f(30.f, 40.f)));
	const FGeometry Text = Root.MakeChild(Size, FSlateLayoutTransform(FVector2f(10.f, 5.f)), FSlateRenderTransform(FQuat2f(0.3f)), FVector2f(0.5f, 0.5f));

	FVector4f Box;
	FVector4f PerPixel;
	PrismTextBox::MakeMapping(Text, Box, PerPixel);
	TestTrue(TEXT("The box's size is the text's"), FVector2f(Box.Z, Box.W).Equals(Size, 1.e-4f));
	const FSlateRenderTransform ToScreen = Text.GetAccumulatedRenderTransform();
	for (const FVector2f Local : { FVector2f(0.f, 0.f), FVector2f(200.f, 0.f), FVector2f(37.f, 41.f), FVector2f(200.f, 50.f) })
	{
		const FVector2f Pixel = ToScreen.TransformPoint(Local);
		const FVector2f Mapped = FVector2f(Box.X, Box.Y) + Pixel.X * FVector2f(PerPixel.X, PerPixel.Y) + Pixel.Y * FVector2f(PerPixel.Z, PerPixel.W);
		TestTrue(FString::Printf(TEXT("%s maps back from the screen (%s)"), *Local.ToString(), *Mapped.ToString()), Mapped.Equals(Local, 1.e-3f));
	}
	return true;
}

/**
 * Every pixel inside a letter has the gradient's colour at its place in the text's box: across both lines, wide and
 * narrow letters alike, the text moved by padding, at DPI scale 1 and 2, and drawn as a Retainer Box draws it (laid out
 * away from the corner of the target, moved there by the renderer's view offset).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientBoxDrawTest, "PrismUI.Text.GradientBoxDraw", PrismTextDrawTests::DrawFlags)
bool FPrismTextGradientBoxDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextGradientTestsPrivate;

	UMaterialInterface* RampMaterial = PrismGradientRamp::GetTextMaterial();
	if (!TestNotNull(TEXT("M_PrismTextGradientRamp exists"), RampMaterial))
	{
		return false;
	}
	RampMaterial->EnsureIsComplete();

	// The ramp and the drawn colour are 8-bit sRGB; between neighbouring texels and in the half-float target a step or
	// two more.
	constexpr int32 MaxSteps = 3;
	constexpr float Padding = 12.f;

	FPrismGradient Linear = ThreeStops(EPrismGradientType::Linear);
	Linear.Angle = 90.f;
	FPrismGradient Vertical = ThreeStops(EPrismGradientType::Linear);
	Vertical.Angle = 180.f;
	FPrismGradient Radial = ThreeStops(EPrismGradientType::Radial);
	Radial.Center = FVector2D(0.3, 0.6);
	Radial.Radius = FVector2D(0.7, 0.5);
	FPrismGradient Angular = ThreeStops(EPrismGradientType::Angular);
	Angular.Angle = 30.f;
	const TPair<const TCHAR*, FPrismGradient> Cases[] = { { TEXT("Linear 90"), Linear }, { TEXT("Linear 180"), Vertical },
		{ TEXT("Radial"), Radial }, { TEXT("Angular"), Angular } };

	struct FDrawCase
	{
		float Scale;
		/** Where the text is laid out in the window, in pixels; not zero: drawn as a Retainer Box draws it. */
		FVector2f WindowPosition;
		const TCHAR* Where;
	};
	const FVector2f RetainerPosition(157.f, 91.f);
	const FDrawCase DrawCases[] = { { 1.f, FVector2f::ZeroVector, TEXT("") }, { 2.f, FVector2f::ZeroVector, TEXT("") },
		{ 1.f, RetainerPosition, TEXT(" in a Retainer Box") }, { 2.f, RetainerPosition, TEXT(" in a Retainer Box") } };

	for (const TPair<const TCHAR*, FPrismGradient>& Case : Cases)
	{
		UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
		Text->SetText(FText::FromString(TEXT("WIW\nIWI")));
		Text->SetTypography(TEXT("Display.Large"));
		Text->SetTextGradient(Case.Value);
		const TSharedRef<SWidget> Root = SNew(SBox).Padding(Padding)[Text->TakeWidget()];
		const FPrismPaint Paint = Resolve(Case.Value, FPrismThemeRegistry::ResolveTheme(Text));

		for (const FDrawCase& DrawCase : DrawCases)
		{
			const float Scale = DrawCase.Scale;
			const FString Name = FString::Printf(TEXT("%s at scale %.0f%s"), Case.Key, Scale, DrawCase.Where);
			FIntPoint Size;
			TArray<FLinearColor> Pixels;
			if (!TestTrue(FString::Printf(TEXT("%s draws"), *Name), PrismTextDrawTests::Draw(Root, Scale, Size, Pixels, DrawCase.WindowPosition)))
			{
				continue;
			}
			const FVector2f BoxSize = FVector2f(Size) / Scale - FVector2f(2.f * Padding);
			int32 Compared = 0;
			int32 Worst = 0;
			FIntPoint WorstAt = FIntPoint::ZeroValue;
			for (int32 Y = 0; Y < Size.Y; ++Y)
			{
				for (int32 X = 0; X < Size.X; ++X)
				{
					const FLinearColor& Pixel = Pixels[Y * Size.X + X];
					// Inside a letter only: at its edge the colour is the letter's coverage too.
					if (Pixel.A < 0.98f)
					{
						continue;
					}
					const FVector2f Local = FVector2f(X + 0.5f, Y + 0.5f) / Scale - FVector2f(Padding);
					if (Paint.Type == EPrismFillType::AngularGradient)
					{
						// The seam is a hard edge and the centre has every colour: either side of them is right.
						const float T = Paint.AngularT(Local, BoxSize);
						if (T < 0.001f || T > 0.999f || (Local - Paint.Center * BoxSize).Size() * Scale < 3.f)
						{
							continue;
						}
					}
					const FColor Drawn = FLinearColor(Pixel.R / Pixel.A, Pixel.G / Pixel.A, Pixel.B / Pixel.A, 1.f).ToFColorSRGB();
					const int32 Error = Steps(Drawn, Paint.Evaluate(Local, BoxSize).ToFColorSRGB());
					if (Error > Worst)
					{
						Worst = Error;
						WorstAt = FIntPoint(X, Y);
					}
					++Compared;
				}
			}
			AddInfo(FString::Printf(TEXT("%s: %d letter pixels, worst %d steps at (%d, %d)"), *Name, Compared, Worst, WorstAt.X, WorstAt.Y));
			TestTrue(FString::Printf(TEXT("%s: the letters are found"), *Name), Compared > 500);
			TestTrue(FString::Printf(TEXT("%s: every letter pixel is the gradient at its place in the box (worst %d steps at %d, %d)"),
				*Name, Worst, WorstAt.X, WorstAt.Y), Worst <= MaxSteps);
		}
	}
	return true;
}

#endif
