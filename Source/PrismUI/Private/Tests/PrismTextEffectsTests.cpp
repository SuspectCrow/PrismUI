#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Materials/Material.h"
#include "Slate/SPrismTextShadow.h"
#include "Styles/PrismTextStyle.h"
#include "Styling/CoreStyle.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTextEffectsTestsPrivate
{
	FPrismTextShadow MakeShadow(const FVector2D& Offset, float Blur, const FPrismColor& Color, bool bVisible = true)
	{
		FPrismTextShadow Shadow(Offset, Blur, Color);
		Shadow.bVisible = bVisible;
		return Shadow;
	}

	/** A User Interface material that is never drawn here: only its place in the font matters. */
	UMaterial* MakeUIMaterial()
	{
		UMaterial* Material = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);
		Material->MaterialDomain = MD_UI;
		return Material;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowMasksTest, "PrismUI.Text.ShadowMasks", PrismTests::Flags)
bool FPrismTextShadowMasksTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextShadow;

	// Blur is a radius, as in Figma and CSS: the Gaussian's deviation is half of it, in pixels at the widget's scale.
	TestEqual(TEXT("Blur 4 at scale 1: a deviation of 2 px"), GetBlurSigma(4.f, 1.f), 2.f);
	TestEqual(TEXT("...at scale 2: 4 px"), GetBlurSigma(4.f, 2.f), 4.f);
	TestEqual(TEXT("A blur past the largest counts as the largest"), GetBlurSigma(1000.f, 1.f), 0.5f * MaxBlur);
	TestEqual(TEXT("A mask keeps three deviations and 2 px around the letters"), GetMaskMargin(4.f, 0.f, 1.f), 8);
	TestEqual(TEXT("...counted in its pixels"), GetMaskMargin(4.f, 0.f, 2.f), 14);
	TestEqual(TEXT("...and the spread besides"), GetMaskMargin(4.f, 3.f, 1.f), 11);
	TestEqual(TEXT("A spread past the largest counts as the largest"), GetMaskMargin(0.f, 1000.f, 1.f), FMath::CeilToInt32(MaxSpread) + 2);

	// The resolution setting, but never so coarse that the blur spans fewer than 1.5 of the mask's pixels.
	TestEqual(TEXT("A hard shadow (spread only) is drawn at full resolution"), GetMaskResolution(0.f, 1.f, 0.25f), 1.f);
	TestEqual(TEXT("A wide blur takes the setting"), GetMaskResolution(24.f, 1.f, 0.5f), 0.5f);
	TestEqual(TEXT("A slight blur stays at full resolution"), GetMaskResolution(2.f, 1.f, 0.25f), 1.f);
	TestEqual(TEXT("A middling blur goes as low as keeps 1.5 px of deviation"), GetMaskResolution(8.f, 1.f, 0.25f), 0.375f);
	TestEqual(TEXT("...counted at the widget's scale"), GetMaskResolution(8.f, 2.f, 0.25f), 0.25f);

	// A spread is copies of the letters over a disc: none past its edge, and no point of it far from a copy.
	TArray<FVector2f> Offsets;
	MakeSpreadOffsets(0.f, 0.f, Offsets);
	TestTrue(TEXT("No spread: the letters once, in place"), Offsets.Num() == 1 && Offsets[0].IsZero());
	constexpr float Spread = 3.f;
	MakeSpreadOffsets(Spread, 0.f, Offsets);
	TestEqual(TEXT("A hard spread of 3 px: three rings a pixel apart"), Offsets.Num(), 1 + 7 + 13 + 19);
	float Furthest = 0.f;
	for (const FVector2f& Offset : Offsets)
	{
		Furthest = FMath::Max(Furthest, Offset.Size());
	}
	TestTrue(FString::Printf(TEXT("The outer ring is the spread (%.3f px)"), Furthest), FMath::IsNearlyEqual(Furthest, Spread, 1.e-3f));
	float WorstGap = 0.f;
	constexpr float SampleStep = 0.25f;
	for (float Y = -Spread; Y <= Spread; Y += SampleStep)
	{
		for (float X = -Spread; X <= Spread; X += SampleStep)
		{
			const FVector2f Point(X, Y);
			if (Point.Size() > Spread)
			{
				continue;
			}
			float Nearest = TNumericLimits<float>::Max();
			for (const FVector2f& Offset : Offsets)
			{
				Nearest = FMath::Min(Nearest, FVector2f::Distance(Point, Offset));
			}
			WorstGap = FMath::Max(WorstGap, Nearest);
		}
	}
	TestTrue(FString::Printf(TEXT("Every point of the disc is within 0.75 px of a copy (%.2f)"), WorstGap), WorstGap <= 0.75f);
	MakeSpreadOffsets(8.f, 4.f, Offsets);
	TestEqual(TEXT("A blur of deviation 4 px smooths rings 4 px apart: two rings for a spread of 8 px"), Offsets.Num(), 1 + 7 + 13);
	MakeSpreadOffsets(1000.f, 0.f, Offsets);
	TestEqual(TEXT("A huge spread keeps to the largest number of rings"), Offsets.Num(), 863);

	// One mask per different blur and spread; hard shadows need none.
	const TSharedRef<SPrismTextShadow> Shadow = SNew(SPrismTextShadow);
	FPrismResolvedTextShadow Hard;
	Hard.Offset = FVector2f(1.f, 2.f);
	Hard.Color = FLinearColor::Black;
	FPrismResolvedTextShadow Soft;
	Soft.Blur = 4.f;
	Soft.Color = FLinearColor::Black;
	FPrismResolvedTextShadow SoftMoved = Soft;
	SoftMoved.Offset = FVector2f(0.f, 3.f);
	FPrismResolvedTextShadow Wide;
	Wide.Blur = 12.f;
	Wide.Color = FLinearColor::White;
	Shadow->SetShadows({ Hard, Soft, SoftMoved, Wide });
	TestEqual(TEXT("Every shadow is painted once"), Shadow->GetNumPasses(), 4);
	TestEqual(TEXT("Shadows with the same blur share a mask"), Shadow->GetNumMasks(), 2);
	Shadow->SetShadows({ Hard, Soft, Wide });
	TestEqual(TEXT("A shadow removed: the masks still in use stay"), Shadow->GetNumMasks(), 2);
	FPrismResolvedTextShadow HardSpread = Hard;
	HardSpread.Spread = 2.f;
	FPrismResolvedTextShadow SoftSpread = Soft;
	SoftSpread.Spread = 2.f;
	Shadow->SetShadows({ Hard, HardSpread, Soft, SoftSpread });
	TestEqual(TEXT("A spread alone needs a mask, and the same blur with another spread another"), Shadow->GetNumMasks(), 3);
	FPrismResolvedTextShadow Huge = Hard;
	Huge.Blur = 1000.f;
	Huge.Spread = 1000.f;
	Shadow->SetShadows({ Huge });
	FPrismResolvedTextShadow Pass;
	TestTrue(TEXT("Blur and spread past the largest are painted as the largest"), Shadow->GetPass(0, Pass) && Pass.Blur == MaxBlur && Pass.Spread == MaxSpread);
	Shadow->SetShadows({ Hard });
	TestEqual(TEXT("Hard shadows need no mask"), Shadow->GetNumMasks(), 0);
	TestEqual(TEXT("Nothing is drawn before a paint"), Shadow->GetNumMaskDraws(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowResolveTest, "PrismUI.Text.ShadowResolve", PrismTests::Flags)
bool FPrismTextShadowResolveTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextEffectsTestsPrivate;
	const UPrismTheme* Dark = UPrismTheme::GetBuiltInTheme();
	const UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();

	FPrismTextEffects Effects;
	Effects.Shadows.Add(MakeShadow(FVector2D(1.0, 2.0), 3.f, FPrismColor(FName(TEXT("Error")))));
	Effects.Shadows.Add(MakeShadow(FVector2D(5.0, 5.0), 0.f, FLinearColor::Red, /*bVisible*/ false));
	Effects.Shadows.Add(MakeShadow(FVector2D(5.0, 5.0), 0.f, FLinearColor(1.f, 1.f, 1.f, 0.f)));
	Effects.Shadows.Add(MakeShadow(FVector2D(0.0, 0.0), -2.f, FLinearColor::Blue));
	Effects.Shadows[0].Spread = 2.f;
	Effects.Shadows[3].Spread = -1.f;

	TArray<FPrismResolvedTextShadow> Resolved;
	Effects.ResolveShadows(Dark, Resolved);
	if (TestEqual(TEXT("Hidden and fully transparent shadows draw nothing"), Resolved.Num(), 2))
	{
		TestTrue(TEXT("The order is kept"), Resolved[0].Offset == FVector2f(1.f, 2.f) && Resolved[1].Color == FLinearColor::Blue);
		TestEqual(TEXT("Blur is kept"), Resolved[0].Blur, 3.f);
		TestEqual(TEXT("A negative blur counts as none"), Resolved[1].Blur, 0.f);
		TestEqual(TEXT("Spread is kept"), Resolved[0].Spread, 2.f);
		TestEqual(TEXT("A negative spread counts as none"), Resolved[1].Spread, 0.f);
		TestTrue(TEXT("A colour token follows the theme"), PrismTests::NearlyEqual(Resolved[0].Color, Dark->GetColor(TEXT("Error"))));
	}
	Effects.ResolveShadows(Light, Resolved);
	TestTrue(TEXT("Another theme, another colour"), Resolved.Num() == 2 && PrismTests::NearlyEqual(Resolved[0].Color, Light->GetColor(TEXT("Error"))));
	TestTrue(TEXT("A list with entries keeps the shadow layer even when none draws"), Effects.HasShadowEntries());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowSlateTest, "PrismUI.Text.ShadowSlate", PrismTests::Flags)
bool FPrismTextShadowSlateTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextShadow;
	const TSharedRef<SPrismTextShadow> Shadow = SNew(SPrismTextShadow);

	TestEqual(TEXT("No shadows: nothing painted"), Shadow->GetNumPasses(), 0);
	TestTrue(TEXT("The shadow layer takes no input"), Shadow->GetVisibility() == EVisibility::HitTestInvisible);
#if WITH_ACCESSIBILITY
	TestTrue(TEXT("Screen readers skip the shadow layer"), Shadow->GetAccessibleBehavior() == EAccessibleBehavior::NotAccessible);
#endif
	TestTrue(TEXT("The letters are white, so each pass's tint is its colour"),
		Shadow->GetColorAndOpacity().IsColorSpecified() && Shadow->GetColorAndOpacity().GetSpecifiedColor() == FLinearColor::White);

	FPrismResolvedTextShadow Top;
	Top.Offset = FVector2f(1.f, 2.f);
	Top.Color = FLinearColor(1.f, 0.f, 0.f, 0.5f);
	FPrismResolvedTextShadow Glow;
	Glow.Blur = 2.f;
	Glow.Color = FLinearColor::White;
	Shadow->SetShadows({ Top, Glow });

	if (TestEqual(TEXT("One pass per shadow"), Shadow->GetNumPasses(), 2))
	{
		FPrismResolvedTextShadow Pass;
		TestTrue(TEXT("The second shadow is painted first, with its blur"), Shadow->GetPass(0, Pass) && Pass == Glow);
		TestTrue(TEXT("The first shadow is painted last, on top, as it is"), Shadow->GetPass(1, Pass) && Pass == Top);
		TestFalse(TEXT("There is no pass past the last"), Shadow->GetPass(2, Pass));
	}
	Shadow->SetShadows({});
	TestEqual(TEXT("Shadows removed: nothing painted"), Shadow->GetNumPasses(), 0);

	// The shadow's font: no materials; the outline keeps its size (it moves the letters) and shows only when the font
	// asks for it on shadows, white so it is tinted.
	FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Regular", 12);
	TStrongObjectPtr<UMaterial> Material(PrismTextEffectsTestsPrivate::MakeUIMaterial());
	Font.FontMaterial = Material.Get();
	Font.OutlineSettings.OutlineSize = 2;
	Font.OutlineSettings.OutlineColor = FLinearColor::Red;
	Font.OutlineSettings.OutlineMaterial = Material.Get();
	Font.OutlineSettings.bApplyOutlineToDropShadows = false;
	FSlateFontInfo ShadowFont = MakeShadowFont(Font);
	TestTrue(TEXT("The text's material does not reach its shadows"), ShadowFont.FontMaterial == nullptr && ShadowFont.OutlineSettings.OutlineMaterial == nullptr);
	TestTrue(TEXT("The outline keeps its size but does not show unless the font asks"),
		ShadowFont.OutlineSettings.OutlineSize == 2 && ShadowFont.OutlineSettings.OutlineColor.A == 0.f);
	Font.OutlineSettings.bApplyOutlineToDropShadows = true;
	ShadowFont = MakeShadowFont(Font);
	TestTrue(TEXT("An outlined shadow shows the outline, in white"), ShadowFont.OutlineSettings.OutlineSize == 2 && ShadowFont.OutlineSettings.OutlineColor == FLinearColor::White);
	TestEqual(TEXT("Size and face are the text's"), ShadowFont.Size, Font.Size);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextEffectsWidgetTest, "PrismUI.Text.EffectsWidget", PrismTests::Flags)
bool FPrismTextEffectsWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextEffectsTestsPrivate;
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();

	// Plain text has no shadow layer: its root is its own text block.
	UPrismText* Plain = NewObject<UPrismText>(GetTransientPackage());
	TestEqual(TEXT("Without shadow entries the text is a bare text block"), Plain->TakeWidget()->GetType(), FName(TEXT("SPrismTextBlock")));
	TestFalse(TEXT("...and has no shadow layer"), Plain->GetShadowWidget().IsValid());
	Plain->ReleaseSlateResources(true);

	FPrismTextEffects Effects;
	Effects.Shadows.Add(MakeShadow(FVector2D(0.0, 2.0), 0.f, FPrismColor(FName(TEXT("Error")))));
	Effects.Shadows.Add(MakeShadow(FVector2D(0.0, 0.0), 4.f, FLinearColor::White, /*bVisible*/ false));

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetText(FText::FromString(TEXT("Hello")));
	Text->SetEffects(Effects);
	{
		const TSharedRef<SWidget> Slate = Text->TakeWidget();
		const TSharedPtr<SPrismTextShadow> Shadow = Text->GetShadowWidget();
		TestEqual(TEXT("With shadow entries the shadow layer sits under the text"), Slate->GetType(), FName(TEXT("SOverlay")));
		if (!TestTrue(TEXT("The shadow layer exists"), Shadow.IsValid()))
		{
			Text->ReleaseSlateResources(true);
			return false;
		}
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Text);
		TestTrue(TEXT("Only the visible shadow is drawn, in its token's colour"), Shadow->GetShadows().Num() == 1
			&& PrismTests::NearlyEqual(Shadow->GetShadows()[0].Color, Theme->GetColor(TEXT("Error"))));

		// The shadow layer shows the same text with the same font and layout.
		TestEqual(TEXT("Same text"), Shadow->GetText().ToString(), FString(TEXT("Hello")));
		Text->SetText(FText::FromString(TEXT("World")));
		TestEqual(TEXT("A new text reaches the shadows"), Shadow->GetText().ToString(), FString(TEXT("World")));
		Text->SetTypography(TEXT("Heading.Large"));
		TestEqual(TEXT("A new text style reaches the shadows"), Shadow->GetFont().Size, Text->GetFont().Size, 0.001f);
		Text->SetMargin(FMargin(3.f));
		const FMargin TextMargin = static_cast<const STextBlock&>(Slate->GetChildren()->GetChildAt(1).Get()).GetMargin();
		TestTrue(TEXT("Layout settings reach the shadows"), Shadow->GetMargin() == TextMargin && TextMargin.Left == 3.f && TextMargin.GetTotalSpaceAlong<Orient_Vertical>() == 6.f);
		Text->SetTextTransformPolicy(ETextTransformPolicy::ToUpper);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Set Text Transform Policy reaches the shadows"), Shadow->GetTransformPolicyImpl() == ETextTransformPolicy::ToUpper);

		// Same size means the same layout: the letters of both sit in the same places.
		const TSharedRef<SWidget> TextBlock = Slate->GetChildren()->GetChildAt(1);
		const auto TestSameSize = [this, &Slate, &Shadow, &TextBlock](const TCHAR* What)
		{
			Slate->SlatePrepass(1.f);
			const FVector2D TextSize = TextBlock->GetDesiredSize();
			const FVector2D ShadowSize = Shadow->GetDesiredSize();
			TestTrue(FString::Printf(TEXT("%s: text %s, shadows %s"), What, *TextSize.ToString(), *ShadowSize.ToString()), TextSize.Equals(ShadowSize, 0.01));
		};
		TestSameSize(TEXT("Text and shadows ask for the same size"));
		Text->SetShadowOffset(FVector2D(-3.0, 4.0));
		TestSameSize(TEXT("...with the engine's own shadow offset, which moves the letters"));
		FSlateFontInfo Outlined = Text->GetFont();
		Outlined.OutlineSettings.OutlineSize = 3;
		Text->SetFont(Outlined);
		TestSameSize(TEXT("...and with an outlined font"));

		// The hidden entry kept the layer, so showing it at run time works.
		Effects.Shadows[1].bVisible = true;
		Text->SetEffects(Effects);
		TestEqual(TEXT("A shadow switched on at run time is drawn"), Shadow->GetShadows().Num(), 2);
		Text->SetThemeOverride(Light);
		TestTrue(TEXT("Shadow colours follow the theme"), PrismTests::NearlyEqual(Shadow->GetShadows()[0].Color, Light->GetColor(TEXT("Error"))));

		// The Details panel sets the property itself and synchronises; it does not call the setter.
		Text->SetThemeOverride(nullptr);
		TestTrue(TEXT("Without the override the shadows follow the surrounding theme"),
			PrismTests::NearlyEqual(Shadow->GetShadows()[0].Color, FPrismThemeRegistry::ResolveTheme(Text)->GetColor(TEXT("Error"))));
		const FObjectProperty* OverrideProperty = FindFProperty<FObjectProperty>(UPrismText::StaticClass(), TEXT("ThemeOverride"));
		if (TestNotNull(TEXT("Theme Override is a property"), OverrideProperty))
		{
			OverrideProperty->SetObjectPropertyValue_InContainer(Text, Light);
			Text->SynchronizeProperties();
			TestTrue(TEXT("Theme Override set in the Details panel recolours the shadows"),
				PrismTests::NearlyEqual(Shadow->GetShadows()[0].Color, Light->GetColor(TEXT("Error"))));
		}

		// The material goes to the letters, never to the shadows.
		TStrongObjectPtr<UMaterial> Material(MakeUIMaterial());
		Effects.Material = Material.Get();
		Text->SetEffects(Effects);
		TestTrue(TEXT("The letters are drawn with the material"), Text->GetFont().FontMaterial == Material.Get());
		TestTrue(TEXT("The shadows are not"), Shadow->GetFont().FontMaterial == nullptr);
		Effects.Material = nullptr;
		Text->SetEffects(Effects);
		TestTrue(TEXT("Removing the material takes it off the letters"), Text->GetFont().FontMaterial == nullptr);
	}
	Text->ReleaseSlateResources(true);
	TestFalse(TEXT("Releasing Slate resources drops the shadow layer"), Text->GetShadowWidget().IsValid());

	// Without a text style, a font material set on the widget itself is left alone; an effect material replaces it
	// while it is set.
	UPrismText* Untyped = NewObject<UPrismText>(GetTransientPackage());
	Untyped->SetTypography(NAME_None);
	TStrongObjectPtr<UMaterial> OwnMaterial(MakeUIMaterial());
	TStrongObjectPtr<UMaterial> EffectMaterial(MakeUIMaterial());
	Untyped->SetFontMaterial(OwnMaterial.Get());
	Untyped->SetEffects(FPrismTextEffects());
	TestTrue(TEXT("The widget's own font material stays"), Untyped->GetFont().FontMaterial == OwnMaterial.Get());
	FPrismTextEffects WithMaterial;
	WithMaterial.Material = EffectMaterial.Get();
	Untyped->SetEffects(WithMaterial);
	TestTrue(TEXT("An effect material takes its place"), Untyped->GetFont().FontMaterial == EffectMaterial.Get());

	// Shadows given to a text built without any: reported once, shown after a rebuild.
	UPrismText* Late = NewObject<UPrismText>(GetTransientPackage());
	Late->TakeWidget();
	AddExpectedMessage(TEXT("Result=NoShadowLayer"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Late->SetEffects(Effects);
	Late->SetEffects(Effects);
	TestFalse(TEXT("No shadow layer appears on a built text"), Late->GetShadowWidget().IsValid());
	Late->ReleaseSlateResources(true);
	Late->TakeWidget();
	TestTrue(TEXT("It appears when the text is built again"), Late->GetShadowWidget().IsValid());
	Late->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextStyleTest, "PrismUI.Text.Style", PrismTests::Flags)
bool FPrismTextStyleTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextEffectsTestsPrivate;

	TStrongObjectPtr<UPrismTextStyle> Style(NewObject<UPrismTextStyle>(GetTransientPackage()));
	Style->Typography = TEXT("Heading.Large");
	Style->ColorMode = EPrismTextColorMode::Custom;
	Style->TextColor = FPrismColor(FName(TEXT("Primary")));
	Style->Effects.Shadows.Add(MakeShadow(FVector2D(0.0, 1.0), 0.f, FLinearColor::Black));
	Style->Effects.Shadows.Add(MakeShadow(FVector2D(0.0, 0.0), 3.f, FLinearColor::White));

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetTypography(TEXT("Label.Small"));
	Text->SetStyle(Style.Get());
	{
		Text->TakeWidget();
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Text);
		TestEqual(TEXT("The style's text style is used (Heading.Large is 32 px)"), Text->GetFont().Size, 24.f, 0.001f);
		TestTrue(TEXT("The style's colour is used"), Text->GetColorAndOpacity().IsColorSpecified()
			&& PrismTests::NearlyEqual(Text->GetColorAndOpacity().GetSpecifiedColor(), Theme->GetColor(TEXT("Primary"))));
		TestTrue(TEXT("The style's shadows build the shadow layer and are drawn"),
			Text->GetShadowWidget().IsValid() && Text->GetShadowWidget()->GetShadows().Num() == 2);

		Text->SetTypography(TEXT("Body.Medium"));
		TestEqual(TEXT("While a style is set, the text's own text style waits"), Text->GetFont().Size, 24.f, 0.001f);
		TestEqual(TEXT("...but is kept"), Text->GetTypography(), FName(TEXT("Body.Medium")));

		Text->SetStyle(nullptr);
		TestEqual(TEXT("Without the style the text's own text style is back (Body.Medium is 16 px)"), Text->GetFont().Size, 12.f, 0.001f);
		TestEqual(TEXT("...and its own (empty) shadow list"), Text->GetShadowWidget()->GetShadows().Num(), 0);
	}
	Text->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextShadowKindsTest, "PrismUI.Text.ShadowKinds", PrismTests::Flags)
bool FPrismTextShadowKindsTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextShadow;
	using namespace PrismTextEffectsTestsPrivate;

	// Each kind keeps only the settings it uses, so a hidden value never makes two shadows differ.
	FPrismTextEffects Effects;
	Effects.Shadows.Add(MakeShadow(FVector2D(3.0, 4.0), 2.f, FLinearColor::Black));
	Effects.Shadows.Add(MakeShadow(FVector2D(3.0, 4.0), 2.f, FLinearColor::Black));
	Effects.Shadows.Add(MakeShadow(FVector2D(3.0, 4.0), 2.f, FLinearColor::Black));
	for (FPrismTextShadow& Shadow : Effects.Shadows)
	{
		Shadow.Spread = 5.f;
	}
	Effects.Shadows[1].Type = EPrismTextShadowType::Inner;
	Effects.Shadows[2].Type = EPrismTextShadowType::Long;
	Effects.Shadows[2].Angle = 495.f;
	Effects.Shadows[2].Length = 30.f;
	Effects.Shadows[2].Fade = 2.f;
	TArray<FPrismResolvedTextShadow> Resolved;
	Effects.ResolveShadows(nullptr, Resolved);
	if (TestEqual(TEXT("Every kind resolves"), Resolved.Num(), 3))
	{
		TestTrue(TEXT("Drop: offset, blur and spread"), Resolved[0].Type == EPrismTextShadowType::Drop && Resolved[0].Offset == FVector2f(3.f, 4.f)
			&& Resolved[0].Spread == 5.f && Resolved[0].Length == 0.f);
		TestTrue(TEXT("Inner: offset and blur, no spread"), Resolved[1].Type == EPrismTextShadowType::Inner && Resolved[1].Offset == FVector2f(3.f, 4.f)
			&& Resolved[1].Blur == 2.f && Resolved[1].Spread == 0.f);
		TestTrue(TEXT("Long: angle, length and fade, no offset or spread"), Resolved[2].Type == EPrismTextShadowType::Long
			&& Resolved[2].Offset.IsZero() && Resolved[2].Spread == 0.f && Resolved[2].Length == 30.f);
		TestEqual(TEXT("A long shadow's angle goes round (495 is 135)"), Resolved[2].Angle, 135.f, 1.e-3f);
		TestEqual(TEXT("Its fade is at most 1"), Resolved[2].Fade, 1.f);
	}

	// A long shadow points as CSS angles do and is copies along its length, the furthest first and faintest.
	TestTrue(TEXT("90 degrees points right"), GetLongDirection(90.f).Equals(FVector2f(1.f, 0.f), 1.e-5f));
	TestTrue(TEXT("180 degrees points down"), GetLongDirection(180.f).Equals(FVector2f(0.f, 1.f), 1.e-5f));
	TArray<FVector2f> Offsets;
	TArray<float> Levels;
	MakeLongOffsets(10.f, 90.f, 1.f, 0.f, Offsets, Levels);
	if (TestEqual(TEXT("A hard long shadow of 10 px: a copy every pixel and the letters"), Offsets.Num(), 11)
		&& TestEqual(TEXT("...each with its level"), Levels.Num(), 11))
	{
		TestTrue(TEXT("The furthest copy comes first, at the far end"), Offsets[0].Equals(FVector2f(10.f, 0.f), 1.e-4f) && Levels[0] == 0.f);
		TestTrue(TEXT("The letters' own place comes last, at full level"), Offsets.Last().IsZero() && Levels.Last() == 1.f);
		TestEqual(TEXT("Half way, half faded"), Levels[5], 0.5f, 1.e-4f);
	}
	MakeLongOffsets(10.f, 90.f, 0.f, 0.f, Offsets, Levels);
	TestTrue(TEXT("Fade 0 keeps every copy at full level"), Levels.Num() > 0 && Levels[0] == 1.f);
	MakeLongOffsets(16.f, 90.f, 1.f, 4.f, Offsets, Levels);
	TestEqual(TEXT("A blur of deviation 4 px smooths copies 4 px apart"), Offsets.Num(), 5);
	MakeLongOffsets(100000.f, 90.f, 1.f, 0.f, Offsets, Levels);
	TestEqual(TEXT("A huge length keeps to the largest number of copies"), Offsets.Num(), MaxLongCopies);

	// A long shadow's mask grows only on the sides it stretches to; an inner one by its offset on every side.
	FPrismResolvedTextShadow Long;
	Long.Type = EPrismTextShadowType::Long;
	Long.Angle = 90.f;
	Long.Length = 20.f;
	FIntPoint Min;
	FIntPoint Max;
	GetMaskMargins(Long, 0.f, 1.f, Min, Max);
	TestTrue(FString::Printf(TEXT("Long, right: 2 px around, 20 more on the right (%s, %s)"), *Min.ToString(), *Max.ToString()),
		Min == FIntPoint(2, 2) && Max == FIntPoint(22, 2));
	FPrismResolvedTextShadow InnerShape;
	InnerShape.Type = EPrismTextShadowType::Inner;
	InnerShape.Spread = 10.f;
	GetMaskMargins(InnerShape, 3.f, 2.f, Min, Max);
	TestTrue(FString::Printf(TEXT("Inner: no spread, its offset on every side (%s, %s)"), *Min.ToString(), *Max.ToString()),
		Min == FIntPoint(8, 8) && Max == FIntPoint(8, 8));

	// Drop and long shadows are painted under the text, inner ones by the layer above it; each kind has its masks.
	const TSharedRef<SPrismTextShadow> Shadow = SNew(SPrismTextShadow);
	Shadow->SetShadows(Resolved);
	TestEqual(TEXT("Drop and long are painted here"), Shadow->GetNumPasses(), 2);
	TestEqual(TEXT("Inner by the layer above"), Shadow->GetNumInnerPasses(), 1);
	TestEqual(TEXT("Three kinds, three masks"), Shadow->GetNumMasks(), 3);
	FPrismResolvedTextShadow HardLong = Resolved[2];
	HardLong.Blur = 0.f;
	FPrismResolvedTextShadow HardInner = Resolved[1];
	HardInner.Blur = 0.f;
	Shadow->SetShadows({ HardLong, HardInner });
	TestEqual(TEXT("Long and inner shadows need a mask even without blur"), Shadow->GetNumMasks(), 2);
	FPrismResolvedTextShadow InnerMoved = HardInner;
	InnerMoved.Offset = FVector2f(-6.f, 1.f);
	Shadow->SetShadows({ HardInner, InnerMoved });
	TestEqual(TEXT("Inner shadows of one shape share a mask"), Shadow->GetNumMasks(), 1);
	TestTrue(TEXT("The first inner shadow makes the inner layer's material"), Shadow->GetInnerShadowMaterial() != nullptr);

	// The inner layer: above the text, collapsed (no layout) without inner shadows, its letters drawn with the material.
	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	Text->SetText(FText::FromString(TEXT("Inner")));
	FPrismTextEffects DropOnly;
	DropOnly.Shadows.Add(MakeShadow(FVector2D(0.0, 2.0), 0.f, FLinearColor::Black));
	Text->SetEffects(DropOnly);
	{
		const TSharedRef<SWidget> Slate = Text->TakeWidget();
		const TSharedPtr<STextBlock> InnerLayer = Text->GetInnerShadowWidget();
		const TSharedPtr<SPrismTextShadow> Under = Text->GetShadowWidget();
		if (TestTrue(TEXT("The inner layer exists with the shadow layer"), InnerLayer.IsValid() && Under.IsValid()))
		{
			TestTrue(TEXT("It sits above the text"), Slate->GetChildren()->Num() == 3 && &Slate->GetChildren()->GetChildAt(2).Get() == InnerLayer.Get());
			TestTrue(TEXT("Without inner shadows it is collapsed"), InnerLayer->GetVisibility() == EVisibility::Collapsed);
			FPrismTextEffects WithInner = DropOnly;
			WithInner.Shadows.Add(MakeShadow(FVector2D(1.0, 1.0), 2.f, FLinearColor::White));
			WithInner.Shadows.Last().Type = EPrismTextShadowType::Inner;
			Text->SetEffects(WithInner);
			TestTrue(TEXT("With one it is shown, and takes no input"), InnerLayer->GetVisibility() == EVisibility::HitTestInvisible);
			TestTrue(TEXT("Its letters are drawn with the inner shadow material"),
				Under->GetInnerShadowMaterial() && InnerLayer->GetFont().FontMaterial == Under->GetInnerShadowMaterial());
			TestTrue(TEXT("Its outline is never drawn"), InnerLayer->GetFont().OutlineSettings.OutlineColor.A == 0.f);
			Text->SetText(FText::FromString(TEXT("Changed")));
			TestEqual(TEXT("The text reaches it"), InnerLayer->GetText().ToString(), FString(TEXT("Changed")));
			Text->SetMargin(FMargin(2.f));
			const FMargin TextMargin = static_cast<const STextBlock&>(Slate->GetChildren()->GetChildAt(1).Get()).GetMargin();
			TestTrue(TEXT("Layout settings reach it"), InnerLayer->GetMargin() == TextMargin && TextMargin.Left == 2.f);
			Slate->SlatePrepass(1.f);
			TestTrue(TEXT("It asks for the text's size"), InnerLayer->GetDesiredSize().Equals(Slate->GetChildren()->GetChildAt(1)->GetDesiredSize(), 0.01f));
			Text->SetEffects(DropOnly);
			TestTrue(TEXT("Inner shadows removed: collapsed again"), InnerLayer->GetVisibility() == EVisibility::Collapsed);
		}
	}
	Text->ReleaseSlateResources(true);
	TestFalse(TEXT("Releasing Slate resources drops the inner layer"), Text->GetInnerShadowWidget().IsValid());
	return true;
}

#endif
