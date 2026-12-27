#include "Algo/Count.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "RenderingThread.h"
#include "Slate/SPrismTextShadow.h"
#include "Slate/WidgetRenderer.h"
#include "Styling/CoreStyle.h"
#include "Tests/PrismTextDrawTestCommon.h"
#include "TextureResource.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/PrismText.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_EDITOR
#include "Materials/MaterialInstanceConstant.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextDrawTestsPrivate
{
	using namespace PrismTextDrawTests;

	/** Draws a line of letters and gives the average colour of each, halfway down the line, left to right. */
	bool LetterColors(FAutomationTestBase& Test, const TSharedRef<SWidget>& Widget, TArray<FLinearColor>& OutLetters)
	{
		FIntPoint Size;
		TArray<FLinearColor> Pixels;
		if (!Test.TestTrue(TEXT("The text draws"), Draw(Widget, 1.f, Size, Pixels)))
		{
			return false;
		}
		const int32 Y = Size.Y / 2;
		OutLetters.Reset();
		FLinearColor Sum = FLinearColor::Transparent;
		int32 Count = 0;
		for (int32 X = 0; X <= Size.X; ++X)
		{
			const FLinearColor Pixel = X < Size.X ? Pixels[Y * Size.X + X] : FLinearColor::Transparent;
			if (Pixel.A > 0.5f)
			{
				// Premultiplied: divide the colour by its opacity.
				Sum += FLinearColor(Pixel.R / Pixel.A, Pixel.G / Pixel.A, Pixel.B / Pixel.A, 1.f);
				++Count;
			}
			else if (Count > 0)
			{
				OutLetters.Add(Sum / static_cast<float>(Count));
				Sum = FLinearColor::Transparent;
				Count = 0;
			}
		}
		return Test.TestTrue(FString::Printf(TEXT("Every letter is found (%d)"), OutLetters.Num()), OutLetters.Num() >= 9);
	}

	const TCHAR* Dominant(const FLinearColor& Color)
	{
		return Color.R >= Color.G && Color.R >= Color.B ? TEXT("red") : (Color.G >= Color.B ? TEXT("green") : TEXT("blue"));
	}

	/** Thirteen narrow letters: the gradient's stops fall on whole letters. */
	const TCHAR* const GradientText = TEXT("IIIIIIIIIIIII");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowDrawTest, "PrismUI.Text.ShadowDraw", PrismTextDrawTestsPrivate::DrawFlags)
bool FPrismTextShadowDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextDrawTestsPrivate;
	if (!LoadMaskMaterial(*this))
	{
		return false;
	}

	const FStroke Stroke;
	const TSharedRef<SPrismTextShadow>& Shadow = Stroke.Shadow;
	FPrismResolvedTextShadow White;
	White.Color = FLinearColor::White;
	const auto DrawRow = [this, &Stroke](float Scale, FProfile& OutProfile)
	{
		TArray<float> Alpha;
		if (!Stroke.DrawRow(*this, Scale, Alpha))
		{
			return false;
		}
		OutProfile = Measure(Alpha);
		return true;
	};

	// A hard shadow: the edge rises within a pixel or two. The measure tells the two apart.
	Shadow->SetShadows({ White });
	FProfile Hard;
	if (DrawRow(1.f, Hard))
	{
		TestTrue(FString::Printf(TEXT("A hard shadow is opaque on the stroke (peak %.2f)"), Hard.PeakAlpha), Hard.PeakAlpha > 0.95f);
		TestTrue(FString::Printf(TEXT("...with a sharp edge (10-90%% in %d px)"), Hard.RiseWidth), Hard.RiseWidth <= 3);
	}
	TestEqual(TEXT("A hard shadow needs no mask"), Shadow->GetNumMaskDraws(), 0);

	// Blur 8: a Gaussian of deviation 4 px at scale 1, 8 px at scale 2. Its 10-90% rise is 2.56 deviations.
	White.Blur = 8.f;
	Shadow->SetShadows({ White });
	for (const float Scale : { 1.f, 2.f })
	{
		FProfile Soft;
		if (!DrawRow(Scale, Soft))
		{
			continue;
		}
		const float Sigma = PrismTextShadow::GetBlurSigma(White.Blur, Scale);
		const float Expected = 2.563f * Sigma;
		AddInfo(FString::Printf(TEXT("Scale %g: peak %.2f at %d, 10-90%% rise %d px, Gaussian %.1f px, hard %d px"),
			Scale, Soft.PeakAlpha, Soft.Peak, Soft.RiseWidth, Expected, Hard.RiseWidth));
		TestTrue(FString::Printf(TEXT("Scale %g: the blurred shadow is drawn (peak %.2f)"), Scale, Soft.PeakAlpha), Soft.PeakAlpha > 0.5f);
		TestTrue(FString::Printf(TEXT("Scale %g: one smooth hump, no copies of the letters"), Scale), Soft.bSingleHump);
		TestTrue(FString::Printf(TEXT("Scale %g: the edge fades over %d px (a Gaussian of deviation %.0f px: %.1f)"), Scale, Soft.RiseWidth, Sigma, Expected),
			Soft.RiseWidth >= 0.6f * Expected && Soft.RiseWidth <= 1.6f * Expected);
	}
	TestEqual(TEXT("One mask per scale it was drawn at"), Shadow->GetNumMaskDraws(), 2);

	// The mask is made again only when what it shows changes.
	FProfile Unused;
	DrawRow(2.f, Unused);
	TestEqual(TEXT("Nothing changed: the mask is reused"), Shadow->GetNumMaskDraws(), 2);
	Shadow->SetText(FText::FromString(TEXT("ll")));
	DrawRow(2.f, Unused);
	TestEqual(TEXT("New text: the mask is made again"), Shadow->GetNumMaskDraws(), 3);
	FPrismResolvedTextShadow Moved = White;
	Moved.Offset = FVector2f(10.f, 0.f);
	Moved.Color = FLinearColor(1.f, 0.f, 0.f, 0.5f);
	Shadow->SetShadows({ Moved });
	DrawRow(2.f, Unused);
	TestEqual(TEXT("Same blur, new offset and colour: the mask is reused"), Shadow->GetNumMaskDraws(), 3);
	Shadow->InvalidateMasks();
	DrawRow(2.f, Unused);
	TestEqual(TEXT("A layout change the owner reports: the mask is made again"), Shadow->GetNumMaskDraws(), 4);

	// The offset moves the blurred shadow.
	Shadow->SetText(FText::FromString(TEXT("l")));
	Shadow->SetShadows({ White });
	FProfile Still;
	FProfile Shifted;
	if (DrawRow(1.f, Still))
	{
		Moved.Color = FLinearColor::White;
		Shadow->SetShadows({ Moved });
		if (DrawRow(1.f, Shifted))
		{
			TestTrue(FString::Printf(TEXT("An offset of 10 moves the blurred shadow 10 px (%d to %d)"), Still.Peak, Shifted.Peak),
				FMath::Abs(Shifted.Peak - Still.Peak - 10) <= 1);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowSpreadDrawTest, "PrismUI.Text.ShadowSpreadDraw", PrismTextDrawTestsPrivate::DrawFlags)
bool FPrismTextShadowSpreadDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextDrawTestsPrivate;
	if (!LoadMaskMaterial(*this))
	{
		return false;
	}

	// Without blur a spread widens the stroke by the spread on each side, and its edge stays sharp.
	const FStroke Stroke;
	FPrismResolvedTextShadow White;
	White.Color = FLinearColor::White;
	constexpr float Spread = 4.f;
	for (const float Scale : { 1.f, 2.f })
	{
		TArray<float> Plain;
		TArray<float> Grown;
		White.Spread = 0.f;
		Stroke.Shadow->SetShadows({ White });
		const bool bPlain = Stroke.DrawRow(*this, Scale, Plain);
		White.Spread = Spread;
		Stroke.Shadow->SetShadows({ White });
		if (!bPlain || !Stroke.DrawRow(*this, Scale, Grown))
		{
			continue;
		}
		const int32 Growth = Width(Grown) - Width(Plain);
		const float Expected = 2.f * Spread * Scale;
		const FProfile Edge = Measure(Grown);
		AddInfo(FString::Printf(TEXT("Scale %g: stroke %d px, with a spread of %g %d px, edge 10-90%% in %d px"),
			Scale, Width(Plain), Spread, Width(Grown), Edge.RiseWidth));
		TestTrue(FString::Printf(TEXT("Scale %g: the stroke grows by %d px (expected %.0f)"), Scale, Growth, Expected),
			FMath::Abs(static_cast<float>(Growth) - Expected) <= 1.5f);
		TestTrue(FString::Printf(TEXT("Scale %g: the spread is opaque (peak %.2f)"), Scale, Edge.PeakAlpha), Edge.PeakAlpha > 0.95f);
		TestTrue(FString::Printf(TEXT("Scale %g: its edge stays sharp (10-90%% in %d px)"), Scale, Edge.RiseWidth), Edge.RiseWidth <= 3);
	}
	TestEqual(TEXT("A spread is drawn from a mask, made once per scale"), Stroke.Shadow->GetNumMaskDraws(), 2);

	// With blur the spread is grown first and blurred after: one smooth hump, wider than the blur alone.
	TArray<float> Blurred;
	TArray<float> BlurredGrown;
	White.Blur = 8.f;
	White.Spread = 0.f;
	Stroke.Shadow->SetShadows({ White });
	const bool bBlurred = Stroke.DrawRow(*this, 1.f, Blurred);
	White.Spread = Spread;
	Stroke.Shadow->SetShadows({ White });
	if (bBlurred && Stroke.DrawRow(*this, 1.f, BlurredGrown))
	{
		const FProfile Profile = Measure(BlurredGrown);
		TestTrue(TEXT("A blurred spread is one smooth hump, no rings of copies"), Profile.bSingleHump);
		const int32 Growth = Width(BlurredGrown) - Width(Blurred);
		TestTrue(FString::Printf(TEXT("A blurred spread of 4 is about 8 px wider at half opacity (%d)"), Growth), Growth >= 6 && Growth <= 10);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowResolutionDrawTest, "PrismUI.Text.ShadowResolutionDraw", PrismTextDrawTestsPrivate::DrawFlags)
bool FPrismTextShadowResolutionDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextDrawTestsPrivate;
	if (!LoadMaskMaterial(*this))
	{
		return false;
	}
	IConsoleVariable* Resolution = IConsoleManager::Get().FindConsoleVariable(TEXT("Prism.TextShadow.Resolution"));
	if (!TestNotNull(TEXT("Prism.TextShadow.Resolution exists"), Resolution))
	{
		return false;
	}

	// Blur 8 at scale 2: a deviation of 8 px on screen, 4 px in a half-resolution mask.
	FPrismResolvedTextShadow White;
	White.Color = FLinearColor::White;
	White.Blur = 8.f;
	constexpr float Scale = 2.f;
	const float Sigma = PrismTextShadow::GetBlurSigma(White.Blur, Scale);
	const float Expected = 2.563f * Sigma;

	// Each on a layer of its own: a mask's texture is made smaller only when it is far too large.
	const float OldValue = Resolution->GetFloat();
	FIntPoint Sizes[2];
	int32 Index = 0;
	for (const float Value : { 1.f, 0.5f })
	{
		Resolution->Set(Value, ECVF_SetByCode);
		const FStroke Stroke;
		Stroke.Shadow->SetShadows({ White });
		TArray<float> Alpha;
		if (Stroke.DrawRow(*this, Scale, Alpha))
		{
			const FProfile Soft = Measure(Alpha);
			Sizes[Index] = Stroke.Shadow->GetMaskTextureSize(0);
			AddInfo(FString::Printf(TEXT("Resolution %g: mask %dx%d, peak %.2f, 10-90%% rise %d px, Gaussian %.1f px"),
				Value, Sizes[Index].X, Sizes[Index].Y, Soft.PeakAlpha, Soft.RiseWidth, Expected));
			TestTrue(FString::Printf(TEXT("Resolution %g: one smooth hump"), Value), Soft.bSingleHump);
			TestTrue(FString::Printf(TEXT("Resolution %g: the edge fades over %d px (%.1f)"), Value, Soft.RiseWidth, Expected),
				Soft.RiseWidth >= 0.6f * Expected && Soft.RiseWidth <= 1.6f * Expected);
		}
		++Index;
	}
	Resolution->Set(OldValue, ECVF_SetByCode);

	const int64 FullPixels = static_cast<int64>(Sizes[0].X) * Sizes[0].Y;
	const int64 HalfPixels = static_cast<int64>(Sizes[1].X) * Sizes[1].Y;
	TestTrue(FString::Printf(TEXT("Half resolution: the mask has under 40%% of the pixels (%lld of %lld)"), HalfPixels, FullPixels),
		FullPixels > 0 && HalfPixels > 0 && HalfPixels * 5 < FullPixels * 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientDrawTest, "PrismUI.Text.GradientDraw", PrismTextDrawTestsPrivate::DrawFlags)
bool FPrismTextGradientDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextDrawTestsPrivate;

	UMaterialInterface* Gradient = LoadObject<UMaterialInterface>(nullptr, TEXT("/PrismUI/Materials/M_PrismTextGradient.M_PrismTextGradient"));
	if (!TestNotNull(TEXT("M_PrismTextGradient exists"), Gradient))
	{
		return false;
	}
	Gradient->EnsureIsComplete();

	// Three stops left to right on real text: red, green, blue, mixed in linear light so each stop is pure.
	const TStrongObjectPtr<UMaterialInstanceDynamic> Instance(UMaterialInstanceDynamic::Create(Gradient, GetTransientPackage()));
	Instance->SetScalarParameterValue(TEXT("Angle"), 90.f);
	Instance->SetScalarParameterValue(TEXT("Blend In sRGB"), 0.f);
	Instance->SetVectorParameterValue(TEXT("Color 1"), FLinearColor::Red);
	Instance->SetScalarParameterValue(TEXT("Position 1"), 0.f);
	Instance->SetVectorParameterValue(TEXT("Color 2"), FLinearColor::Green);
	Instance->SetScalarParameterValue(TEXT("Position 2"), 0.5f);
	Instance->SetVectorParameterValue(TEXT("Color 3"), FLinearColor::Blue);
	Instance->SetScalarParameterValue(TEXT("Position 3"), 1.f);

	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 48);
	Font.FontMaterial = Instance.Get();
	const TSharedRef<STextBlock> Text = SNew(STextBlock)
		.Text(FText::FromString(GradientText))
		.Font(Font)
		.ColorAndOpacity(FSlateColor(FLinearColor::White));

	TArray<FLinearColor> Letters;
	Instance->SetScalarParameterValue(TEXT("Stop Count"), 3.f);
	if (LetterColors(*this, Text, Letters))
	{
		const FLinearColor& Middle = Letters[Letters.Num() / 2];
		TestEqual(FString::Printf(TEXT("Stop Count 3: the first letter is red (%s)"), *Letters[0].ToString()), FString(Dominant(Letters[0])), FString(TEXT("red")));
		TestEqual(FString::Printf(TEXT("Stop Count 3: the middle letter is green (%s)"), *Middle.ToString()), FString(Dominant(Middle)), FString(TEXT("green")));
		TestEqual(FString::Printf(TEXT("Stop Count 3: the last letter is blue (%s)"), *Letters.Last().ToString()), FString(Dominant(Letters.Last())), FString(TEXT("blue")));
	}

	// Two stops ignore the third: red at the start, green from the middle on.
	Instance->SetScalarParameterValue(TEXT("Stop Count"), 2.f);
	if (LetterColors(*this, Text, Letters))
	{
		TestEqual(FString::Printf(TEXT("Stop Count 2: the last letter stays green (%s)"), *Letters.Last().ToString()), FString(Dominant(Letters.Last())), FString(TEXT("green")));
	}
	return true;
}

#if WITH_EDITOR

/** The checklist's steps: a Material Instance asset edited as the Material Instance Editor edits it, on a Prism Text. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextGradientInstanceDrawTest, "PrismUI.Text.GradientInstanceDraw", PrismTextDrawTestsPrivate::DrawFlags)
bool FPrismTextGradientInstanceDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextDrawTestsPrivate;

	UMaterialInterface* Gradient = LoadObject<UMaterialInterface>(nullptr, TEXT("/PrismUI/Materials/M_PrismTextGradient.M_PrismTextGradient"));
	if (!TestNotNull(TEXT("M_PrismTextGradient exists"), Gradient))
	{
		return false;
	}
	Gradient->EnsureIsComplete();

	// The parent's other defaults stay: the light gold first stop and mixing in sRGB.
	const TStrongObjectPtr<UMaterialInstanceConstant> Instance(NewObject<UMaterialInstanceConstant>(GetTransientPackage()));
	Instance->SetParentEditorOnly(Gradient);
	Instance->SetScalarParameterValueEditorOnly(FName(TEXT("Angle")), 90.f);
	Instance->SetScalarParameterValueEditorOnly(FName(TEXT("Stop Count")), 3.f);
	Instance->SetVectorParameterValueEditorOnly(FName(TEXT("Color 2")), FLinearColor::Red);
	Instance->SetScalarParameterValueEditorOnly(FName(TEXT("Position 2")), 0.5f);
	Instance->SetVectorParameterValueEditorOnly(FName(TEXT("Color 3")), FLinearColor::Blue);
	Instance->SetScalarParameterValueEditorOnly(FName(TEXT("Position 3")), 1.f);
	Instance->PostEditChange();

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetText(FText::FromString(GradientText));
	Text->SetTypography(TEXT("Display.Large"));
	Text->SetColorMode(EPrismTextColorMode::Custom);
	Text->SetTextColor(FPrismColor(FLinearColor::White));
	FPrismTextEffects Effects;
	Effects.Material = Instance.Get();
	Text->SetEffects(Effects);
	const TSharedRef<SWidget> Widget = Text->TakeWidget();

	TArray<FLinearColor> Letters;
	if (LetterColors(*this, Widget, Letters))
	{
		const FLinearColor& First = Letters[0];
		const FLinearColor& Middle = Letters[Letters.Num() / 2];
		const FLinearColor& Last = Letters.Last();
		TestTrue(FString::Printf(TEXT("Stop Count 3: the first letter is gold (%s)"), *First.ToString()), First.R > 0.8f && First.G > 0.5f && First.B < 0.6f * First.G);
		TestTrue(FString::Printf(TEXT("Stop Count 3: the middle letter is red (%s)"), *Middle.ToString()), Middle.R > 0.5f && Middle.G < 0.2f && Middle.B < 0.2f);
		TestEqual(FString::Printf(TEXT("Stop Count 3: the last letter is blue (%s)"), *Last.ToString()), FString(Dominant(Last)), FString(TEXT("blue")));
	}

	// Back to two stops, as the parent has: the line ends red.
	Instance->SetScalarParameterValueEditorOnly(FName(TEXT("Stop Count")), 2.f);
	Instance->PostEditChange();
	if (LetterColors(*this, Widget, Letters))
	{
		TestEqual(FString::Printf(TEXT("Stop Count 2: the last letter is red (%s)"), *Letters.Last().ToString()), FString(Dominant(Letters.Last())), FString(TEXT("red")));
	}
	return true;
}

#endif

#endif
