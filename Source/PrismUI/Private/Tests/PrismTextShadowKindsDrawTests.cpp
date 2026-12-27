#include "Tests/PrismTextDrawTestCommon.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextShadowKindsDrawTestsPrivate
{
	using namespace PrismTextDrawTests;

	/** The inner shadow material, loaded and compiled: while its shaders compile the engine draws a fallback instead. */
	bool LoadInnerMaterial(FAutomationTestBase& Test)
	{
		UMaterialInterface* Material = PrismTextShadow::GetInnerMaterial();
		if (!Test.TestNotNull(TEXT("M_PrismTextInnerShadow exists"), Material))
		{
			return false;
		}
		Material->EnsureIsComplete();
		return true;
	}

	/** The first and last pixel of a row at least half opaque, or INDEX_NONE. */
	FIntPoint OpaqueSpan(const TArray<float>& Alpha)
	{
		FIntPoint Span(INDEX_NONE, INDEX_NONE);
		for (int32 X = 0; X < Alpha.Num(); ++X)
		{
			if (Alpha[X] >= 0.5f)
			{
				Span.X = Span.X == INDEX_NONE ? X : Span.X;
				Span.Y = X;
			}
		}
		return Span;
	}

	/** A Prism Text of one thick black stroke, padded so it sits away from the corner of the picture. */
	struct FTextStroke
	{
		UPrismText* Text = nullptr;
		TSharedPtr<SWidget> Root;

		explicit FTextStroke(const FPrismTextEffects& Effects)
		{
			Text = NewObject<UPrismText>(GetTransientPackage());
			Text->AddToRoot();
			Text->SetTypography(NAME_None);
			Text->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 72));
			Text->SetText(FText::FromString(TEXT("l")));
			Text->SetTextColor(FPrismColor(FLinearColor::Black));
			Text->SetEffects(Effects);
			Root = SNew(SBox).Padding(StrokePadding)[Text->TakeWidget()];
		}

		~FTextStroke()
		{
			Root.Reset();
			Text->ReleaseSlateResources(true);
			Text->RemoveFromRoot();
		}

		/** The colours across the stroke, halfway down its line. */
		bool DrawRow(FAutomationTestBase& Test, float Scale, TArray<FLinearColor>& OutRow) const
		{
			FIntPoint Size;
			TArray<FLinearColor> Pixels;
			if (!Test.TestTrue(TEXT("The text draws"), Draw(Root.ToSharedRef(), Scale, Size, Pixels)))
			{
				return false;
			}
			const int32 Y = FMath::RoundToInt32((StrokePadding + 0.5f * Text->GetShadowWidget()->GetDesiredSize().Y) * Scale);
			OutRow.Reset(Size.X);
			OutRow.Append(&Pixels[Y * Size.X], Size.X);
			return true;
		}
	};

	FPrismTextShadow MakeInner(const FVector2D& Offset, float Blur, const FLinearColor& Color)
	{
		FPrismTextShadow Shadow(Offset, Blur, Color);
		Shadow.Type = EPrismTextShadowType::Inner;
		return Shadow;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextLongShadowDrawTest, "PrismUI.Text.LongShadowDraw", PrismTextDrawTests::DrawFlags)
bool FPrismTextLongShadowDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextShadowKindsDrawTestsPrivate;
	if (!LoadMaskMaterial(*this))
	{
		return false;
	}

	// Pointing right, solid: the stroke grows by the length on the right only, and stays opaque to its end.
	const FStroke Stroke;
	FPrismResolvedTextShadow Letters;
	Letters.Color = FLinearColor::White;
	FPrismResolvedTextShadow Long = Letters;
	Long.Type = EPrismTextShadowType::Long;
	Long.Angle = 90.f;
	Long.Length = 20.f;
	Long.Fade = 0.f;
	for (const float Scale : { 1.f, 2.f })
	{
		TArray<float> Plain;
		TArray<float> Solid;
		Stroke.Shadow->SetShadows({ Letters });
		const bool bPlain = Stroke.DrawRow(*this, Scale, Plain);
		Stroke.Shadow->SetShadows({ Long });
		if (!bPlain || !Stroke.DrawRow(*this, Scale, Solid))
		{
			continue;
		}
		const FIntPoint PlainSpan = OpaqueSpan(Plain);
		const FIntPoint SolidSpan = OpaqueSpan(Solid);
		AddInfo(FString::Printf(TEXT("Scale %g: stroke %s, with a long shadow of 20 %s"), Scale, *PlainSpan.ToString(), *SolidSpan.ToString()));
		TestTrue(FString::Printf(TEXT("Scale %g: it starts where the stroke does"), Scale), FMath::Abs(SolidSpan.X - PlainSpan.X) <= 1);
		TestTrue(FString::Printf(TEXT("Scale %g: it ends %.0f px further right (%d)"), Scale, 20.f * Scale, SolidSpan.Y - PlainSpan.Y),
			FMath::Abs(static_cast<float>(SolidSpan.Y - PlainSpan.Y) - 20.f * Scale) <= 1.5f);
		TestEqual(FString::Printf(TEXT("Scale %g: solid, no gaps"), Scale), Width(Solid), SolidSpan.Y - SolidSpan.X + 1);
	}

	// Fade 1: opaque at the letters, fading out towards the end, never brighter further out.
	Long.Fade = 1.f;
	Stroke.Shadow->SetShadows({ Long });
	TArray<float> Faded;
	if (Stroke.DrawRow(*this, 1.f, Faded))
	{
		const FProfile Profile = Measure(Faded);
		TestTrue(FString::Printf(TEXT("Faded: opaque on the stroke (peak %.2f)"), Profile.PeakAlpha), Profile.PeakAlpha > 0.95f);
		TestTrue(TEXT("Faded: one hump, falling towards the end"), Profile.bSingleHump);
		int32 Right = Faded.Num() - 1;
		while (Right > 0 && Faded[Right] <= 0.f)
		{
			--Right;
		}
		const float Middle = Faded[FMath::Max(Right - 10, 0)];
		TestTrue(FString::Printf(TEXT("Faded: half way along it is part transparent (%.2f)"), Middle), Middle > 0.2f && Middle < 0.9f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextInnerShadowDrawTest, "PrismUI.Text.InnerShadowDraw", PrismTextDrawTests::DrawFlags)
bool FPrismTextInnerShadowDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextShadowKindsDrawTestsPrivate;
	if (!LoadMaskMaterial(*this) || !LoadInnerMaterial(*this))
	{
		return false;
	}

	// A hard red inner shadow moved 4 right shades the stroke's left edge: its left 4 units are red and the rest is the
	// text's black. Nothing is drawn outside the letters.
	constexpr float OffsetX = 4.f;
	FPrismTextEffects Effects;
	Effects.Shadows.Add(MakeInner(FVector2D(OffsetX, 0.0), 0.f, FLinearColor::Red));
	const FTextStroke Stroke(Effects);
	for (const float Scale : { 1.f, 2.f })
	{
		TArray<FLinearColor> Row;
		if (!Stroke.DrawRow(*this, Scale, Row))
		{
			continue;
		}
		int32 Red = 0;
		int32 Black = 0;
		int32 Outside = 0;
		for (const FLinearColor& Pixel : Row)
		{
			if (Pixel.A < 0.05f)
			{
				continue;
			}
			// Premultiplied: a pixel at the letters' edge is part covered; judge the colour, count the full ones.
			if (Pixel.A < 0.95f)
			{
				++Outside;
				continue;
			}
			Red += Pixel.R > 0.8f && Pixel.G < 0.1f ? 1 : 0;
			Black += Pixel.R < 0.1f && Pixel.G < 0.1f && Pixel.B < 0.1f ? 1 : 0;
		}
		AddInfo(FString::Printf(TEXT("Scale %g: %d red, %d black, %d part-covered pixels"), Scale, Red, Black, Outside));
		TestTrue(FString::Printf(TEXT("Scale %g: the shadow is %.0f px wide (%d)"), Scale, OffsetX * Scale, Red),
			FMath::Abs(static_cast<float>(Red) - OffsetX * Scale) <= 1.5f);
		TestTrue(FString::Printf(TEXT("Scale %g: the rest of the stroke is the text's colour (%d)"), Scale, Black), Black > Red);
		TestTrue(FString::Printf(TEXT("Scale %g: nothing outside the letters but their edge (%d)"), Scale, Outside), Outside <= 6);
		const int32 FirstOpaque = Row.IndexOfByPredicate([](const FLinearColor& Pixel) { return Pixel.A >= 0.95f; });
		TestTrue(FString::Printf(TEXT("Scale %g: the red is on the left"), Scale), FirstOpaque != INDEX_NONE && Row[FirstOpaque].R > 0.8f);
	}
	TestEqual(TEXT("Its texture is made once per scale"), Stroke.Text->GetShadowWidget()->GetNumInnerDraws(), 2);

	// With blur it fades into the stroke: red at the left edge, black in the middle, no hard step between.
	Effects.Shadows[0] = MakeInner(FVector2D(OffsetX, 0.0), 8.f, FLinearColor::Red);
	Stroke.Text->SetEffects(Effects);
	TArray<FLinearColor> Soft;
	if (Stroke.DrawRow(*this, 1.f, Soft))
	{
		TArray<float> Reds;
		for (const FLinearColor& Pixel : Soft)
		{
			if (Pixel.A >= 0.95f)
			{
				Reds.Add(Pixel.R);
			}
		}
		const bool bFound = Reds.Num() > 8;
		TestTrue(TEXT("The blurred shadow is red at the left edge"), bFound && Reds[0] > 0.4f);
		bool bFalls = bFound;
		for (int32 Index = 1; bFound && Index < Reds.Num() / 2; ++Index)
		{
			bFalls &= Reds[Index] <= Reds[Index - 1] + 0.02f;
		}
		TestTrue(TEXT("...and fades towards the middle without a step"), bFalls && Reds[Reds.Num() / 2] < Reds[0]);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowMaskReuseDrawTest, "PrismUI.Text.ShadowMaskReuseDraw", PrismTextDrawTests::DrawFlags)
bool FPrismTextShadowMaskReuseDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextShadowKindsDrawTestsPrivate;
	if (!LoadMaskMaterial(*this))
	{
		return false;
	}

	// A Blueprint that sets the same text every frame leaves the masks alone; a new text or a layout change does not.
	FPrismTextEffects Effects;
	Effects.Shadows.Add(FPrismTextShadow(FVector2D(0.0, 2.0), 8.f, FLinearColor::Black));
	const FTextStroke Stroke(Effects);
	const TSharedPtr<SPrismTextShadow> Shadow = Stroke.Text->GetShadowWidget();
	TArray<FLinearColor> Row;
	Stroke.DrawRow(*this, 1.f, Row);
	TestEqual(TEXT("The first paint makes the mask"), Shadow->GetNumMaskDraws(), 1);
	for (int32 Frame = 0; Frame < 3; ++Frame)
	{
		Stroke.Text->SetText(FText::FromString(TEXT("l")));
		Stroke.Text->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 72));
		Stroke.Text->SetMargin(FMargin(0.f));
		Stroke.DrawRow(*this, 1.f, Row);
	}
	TestEqual(TEXT("The same text, font and margin set again: the mask is kept"), Shadow->GetNumMaskDraws(), 1);
	Stroke.Text->SetText(FText::FromString(TEXT("ll")));
	Stroke.DrawRow(*this, 1.f, Row);
	TestEqual(TEXT("A new text: the mask is made again"), Shadow->GetNumMaskDraws(), 2);
	Stroke.Text->SetJustification(ETextJustify::Right);
	Stroke.DrawRow(*this, 1.f, Row);
	TestEqual(TEXT("A layout change the mask cannot see: made again"), Shadow->GetNumMaskDraws(), 3);

	// A new blur (an animation, a slider) takes the texture of the mask it replaces instead of making another.
	const FStroke Plain;
	FPrismResolvedTextShadow Soft;
	Soft.Color = FLinearColor::White;
	Soft.Blur = 8.f;
	Plain.Shadow->SetShadows({ Soft });
	TArray<float> Alpha;
	Plain.DrawRow(*this, 1.f, Alpha);
	const UTextureRenderTarget2D* First = Plain.Shadow->GetMaskTexture(0);
	Soft.Blur = 9.f;
	Plain.Shadow->SetShadows({ Soft });
	Plain.DrawRow(*this, 1.f, Alpha);
	TestTrue(TEXT("A new blur reuses the old mask's texture"), First != nullptr && Plain.Shadow->GetMaskTexture(0) == First);
	TestEqual(TEXT("...and draws it again"), Plain.Shadow->GetNumMaskDraws(), 2);
	return true;
}

#endif
