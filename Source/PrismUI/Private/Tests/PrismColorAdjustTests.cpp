#include "Core/PrismColorMath.h"
#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Engine/Texture2D.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismLook.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismStateShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismColorAdjustTests
{
	/** A grey whose sRGB-encoded value is the given one. */
	FLinearColor EncodedGrey(float Encoded, float Alpha = 1.f)
	{
		const float Linear = PrismColorMath::SRGBToLinear(Encoded);
		return FLinearColor(Linear, Linear, Linear, Alpha);
	}

	float Encoded(float Linear)
	{
		return PrismColorMath::LinearToSRGB(Linear);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorAdjustApplyTest, "PrismUI.ColorAdjust.Apply", PrismTests::Flags)
bool FPrismColorAdjustApplyTest::RunTest(const FString& Parameters)
{
	using namespace PrismColorAdjustTests;

	// The default changes nothing, not even a colour brighter than white that an adjustment would clamp.
	const FLinearColor Bright(2.f, 0.5f, 0.1f, 0.7f);
	FPrismResolvedColorAdjust Adjust;
	TestTrue(TEXT("The default is the identity"), Adjust.IsIdentity());
	TestTrue(TEXT("The identity returns the colour untouched"), Adjust.Apply(Bright) == Bright);
	TestTrue(TEXT("The default struct resolves to the identity"), FPrismColorAdjust().Resolve(nullptr).IsIdentity());

	const FLinearColor HalfRed(1.f, 0.f, 0.f, 0.5f);

	// Brightness mixes toward white or black in sRGB, so +0.5 on black is the sRGB middle grey.
	Adjust = FPrismResolvedColorAdjust();
	Adjust.Brightness = 1.f;
	TestTrue(TEXT("Brightness +1 is white, alpha kept"), PrismTests::NearlyEqual(Adjust.Apply(HalfRed), FLinearColor(1.f, 1.f, 1.f, 0.5f)));
	Adjust.Brightness = -1.f;
	TestTrue(TEXT("Brightness -1 is black, alpha kept"), PrismTests::NearlyEqual(Adjust.Apply(HalfRed), FLinearColor(0.f, 0.f, 0.f, 0.5f)));
	Adjust.Brightness = 0.5f;
	TestTrue(TEXT("Brightness lightens black in sRGB"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::Black), EncodedGrey(0.5f)));
	Adjust.Brightness = -0.5f;
	TestTrue(TEXT("Brightness darkens white in sRGB"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::White), EncodedGrey(0.5f)));

	// Saturation 0 is the luma grey: a pure blue turns dark, a pure green light, never white.
	Adjust = FPrismResolvedColorAdjust();
	Adjust.Saturation = 0.f;
	TestTrue(TEXT("Saturation 0 turns red into its luma grey"), PrismTests::NearlyEqual(Adjust.Apply(HalfRed), EncodedGrey(0.2126f, 0.5f)));
	TestTrue(TEXT("Saturation 0 turns blue dark"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::Blue), EncodedGrey(0.0722f)));
	TestTrue(TEXT("Saturation 0 turns green light"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::Green), EncodedGrey(0.7152f)));
	Adjust.Saturation = 0.5f;
	const FLinearColor HalfSaturated = Adjust.Apply(FLinearColor::Red);
	TestTrue(TEXT("Saturation 0.5 is halfway to grey in sRGB"), FMath::IsNearlyEqual(Encoded(HalfSaturated.R), (1.f + 0.2126f) * 0.5f, 0.005f)
		&& FMath::IsNearlyEqual(Encoded(HalfSaturated.G), 0.2126f * 0.5f, 0.005f));
	Adjust.Saturation = 2.f;
	TestTrue(TEXT("Saturation above 1 stays inside 0..1"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::Red), FLinearColor::Red));

	// Hue turns around the wheel; a full turn is the identity.
	Adjust = FPrismResolvedColorAdjust();
	Adjust.HueShift = 180.f;
	TestTrue(TEXT("Hue 180 turns red into cyan"), PrismTests::NearlyEqual(Adjust.Apply(HalfRed), FLinearColor(0.f, 1.f, 1.f, 0.5f)));
	Adjust.HueShift = -240.f;
	TestTrue(TEXT("Hue -240 turns red into green"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::Red), FLinearColor::Green));
	Adjust.HueShift = 360.f;
	TestTrue(TEXT("A full turn is the identity"), Adjust.IsIdentity());
	Adjust.HueShift = 90.f;
	TestTrue(TEXT("Hue leaves grey alone"), PrismTests::NearlyEqual(Adjust.Apply(EncodedGrey(0.5f)), EncodedGrey(0.5f)));

	// Tint mixes last, after brightness.
	Adjust = FPrismResolvedColorAdjust();
	Adjust.Tint = FLinearColor::Green;
	Adjust.TintAmount = 1.f;
	TestTrue(TEXT("Full tint is the tint, alpha kept"), PrismTests::NearlyEqual(Adjust.Apply(HalfRed), FLinearColor(0.f, 1.f, 0.f, 0.5f)));
	Adjust.Tint = FLinearColor::White;
	Adjust.TintAmount = 0.5f;
	TestTrue(TEXT("Half a white tint on black is the sRGB middle grey"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::Black), EncodedGrey(0.5f)));
	Adjust.Brightness = -1.f;
	TestTrue(TEXT("Tint comes after brightness"), PrismTests::NearlyEqual(Adjust.Apply(FLinearColor::White), EncodedGrey(0.5f)));

	// The editable struct: the tint's opacity scales the amount, and values are kept in range.
	FPrismColorAdjust Editable;
	Editable.Tint = FPrismColor(FLinearColor(1.f, 1.f, 1.f, 0.5f));
	Editable.TintAmount = 1.f;
	const FPrismResolvedColorAdjust FromEditable = Editable.Resolve(nullptr);
	TestEqual(TEXT("Tint opacity scales the amount"), FromEditable.TintAmount, 0.5f);
	TestEqual(TEXT("The resolved tint is opaque"), FromEditable.Tint.A, 1.f);
	TestTrue(TEXT("Tint at half opacity mixes halfway"), PrismTests::NearlyEqual(FromEditable.Apply(FLinearColor::Black), EncodedGrey(0.5f)));
	Editable = FPrismColorAdjust();
	Editable.Brightness = FPrismScalar(3.f);
	Editable.Saturation = -1.f;
	TestEqual(TEXT("Brightness is clamped to 1"), Editable.Resolve(nullptr).Brightness, 1.f);
	TestEqual(TEXT("Saturation is not negative"), Editable.Resolve(nullptr).Saturation, 0.f);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorAdjustTokenTest, "PrismUI.ColorAdjust.Token", PrismTests::Flags)
bool FPrismColorAdjustTokenTest::RunTest(const FString& Parameters)
{
	using namespace PrismColorAdjustTests;

	// One adjustment, two themes: the dark one lightens on hover, the light one darkens.
	const FName HoverToken(TEXT("Adjust.Hover"));
	UPrismTheme* Dark = NewObject<UPrismTheme>(GetTransientPackage());
	Dark->Parent = UPrismTheme::GetBuiltInTheme();
	Dark->Numbers.Add(HoverToken, 0.25f);
	UPrismTheme* Light = NewObject<UPrismTheme>(GetTransientPackage());
	Light->Parent = UPrismTheme::GetBuiltInLightTheme();
	Light->Numbers.Add(HoverToken, -0.25f);

	FPrismColorAdjust Hover;
	Hover.Brightness = FPrismScalar(HoverToken, 0.f);
	const FLinearColor Grey = EncodedGrey(0.5f);
	TestTrue(TEXT("The dark theme lightens"), PrismTests::NearlyEqual(Hover.Resolve(Dark).Apply(Grey), EncodedGrey(0.625f)));
	TestTrue(TEXT("The light theme darkens"), PrismTests::NearlyEqual(Hover.Resolve(Light).Apply(Grey), EncodedGrey(0.375f)));
	TestTrue(TEXT("Without the token the fallback value is used"), Hover.Resolve(nullptr).IsIdentity());

	// A colour token as the tint follows the theme too.
	FPrismColorAdjust Warning;
	Warning.Tint = FPrismColor(FName(TEXT("Error")));
	Warning.TintAmount = 1.f;
	const FLinearColor Error = UPrismTheme::GetBuiltInTheme()->GetColor(TEXT("Error"));
	TestTrue(TEXT("A tint token resolves against the theme"), PrismTests::SameRGB(Warning.Resolve(UPrismTheme::GetBuiltInTheme()).Apply(FLinearColor::Black), Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorAdjustCombineTest, "PrismUI.ColorAdjust.Combine", PrismTests::Flags)
bool FPrismColorAdjustCombineTest::RunTest(const FString& Parameters)
{
	FPrismResolvedColorAdjust Selected;
	Selected.Brightness = 0.1f;
	Selected.Saturation = 0.5f;
	Selected.HueShift = 30.f;
	Selected.Tint = FLinearColor::Red;
	Selected.TintAmount = 0.2f;

	FPrismResolvedColorAdjust Hovered;
	Hovered.Brightness = 0.08f;
	Hovered.Saturation = 0.5f;
	Hovered.HueShift = 15.f;

	FPrismResolvedColorAdjust Both = Selected;
	Both.Combine(Hovered);
	TestEqual(TEXT("Brightness adds up"), Both.Brightness, 0.18f, 1.e-5f);
	TestEqual(TEXT("Saturation multiplies"), Both.Saturation, 0.25f);
	TestEqual(TEXT("Hue adds up"), Both.HueShift, 45.f);
	TestTrue(TEXT("A later state without a tint keeps the earlier tint"), Both.Tint == FLinearColor::Red && Both.TintAmount == 0.2f);

	FPrismResolvedColorAdjust Error;
	Error.Tint = FLinearColor::Green;
	Error.TintAmount = 0.6f;
	Both.Combine(Error);
	TestTrue(TEXT("A later tint replaces the earlier one"), Both.Tint == FLinearColor::Green && Both.TintAmount == 0.6f);

	FPrismResolvedColorAdjust Bright;
	Bright.Brightness = 0.8f;
	FPrismResolvedColorAdjust Brighter = Bright;
	Brighter.Combine(Bright);
	TestEqual(TEXT("Combined brightness stays inside -1..1"), Brighter.Brightness, 1.f);

	FPrismResolvedColorAdjust Identity;
	Identity.Combine(FPrismResolvedColorAdjust());
	TestTrue(TEXT("Two identities make an identity"), Identity.IsIdentity());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorAdjustAppearanceTest, "PrismUI.ColorAdjust.Appearance", PrismTests::Flags)
bool FPrismColorAdjustAppearanceTest::RunTest(const FString& Parameters)
{
	using namespace PrismColorAdjustTests;

	const FLinearColor RedGrey = EncodedGrey(0.2126f);
	const FLinearColor BlueGrey = EncodedGrey(0.0722f);

	FPrismShapeAppearance Appearance = FPrismShapeAppearance::MakeSolid(FPrismColor(FLinearColor::Red));
	Appearance.Fills.Add(FPrismFill::MakeLinearGradient(90.f, FPrismColor(FLinearColor::Red), FPrismColor(FLinearColor::Blue)));
	FPrismFill ImageFill{ FPrismColor(FLinearColor::Red) };
	ImageFill.Type = EPrismFillType::Image;
	ImageFill.Image.SetResourceObject(NewObject<UTexture2D>(GetTransientPackage()));
	Appearance.Fills.Add(ImageFill);
	Appearance.Strokes.Emplace(FPrismColor(FLinearColor::Red), 1.f);
	FPrismStroke PerSide{ FPrismColor(FLinearColor::Red), 1.f };
	PerSide.bPerSideColor = true;
	PerSide.LeftColor = PerSide.TopColor = PerSide.RightColor = PerSide.BottomColor = FPrismColor(FLinearColor::Blue);
	Appearance.Strokes.Add(PerSide);
	FPrismShadow Glow;
	Glow.Color = FPrismColor(FLinearColor::Red);
	Appearance.Shadows.Add(Glow);

	FPrismShapeDesc Desc;
	Appearance.Resolve(nullptr, Desc);
	if (!TestTrue(TEXT("Every layer resolves"), Desc.Fills.Num() == 3 && Desc.Strokes.Num() == 2 && Desc.Shadows.Num() == 1))
	{
		return false;
	}
	TestTrue(TEXT("Without an adjustment the colours are untouched"), Desc.Fills[0].Color == FLinearColor::Red && Desc.Strokes[0].Paint.Color == FLinearColor::Red);

	Appearance.ColorAdjust.Saturation = 0.f;
	Appearance.Resolve(nullptr, Desc);
	TestTrue(TEXT("Solid fill"), PrismTests::NearlyEqual(Desc.Fills[0].Color, RedGrey));
	TestTrue(TEXT("Gradient stops"), PrismTests::NearlyEqual(Desc.Fills[1].Stops[0].Color, RedGrey) && PrismTests::NearlyEqual(Desc.Fills[1].Stops[1].Color, BlueGrey));
	TestTrue(TEXT("Image tint"), PrismTests::NearlyEqual(Desc.Fills[2].Color, RedGrey));
	TestTrue(TEXT("Stroke"), PrismTests::NearlyEqual(Desc.Strokes[0].Paint.Color, RedGrey));
	TestTrue(TEXT("Per-side stroke colours"), PrismTests::NearlyEqual(Desc.Strokes[1].SideColors[0], BlueGrey) && PrismTests::NearlyEqual(Desc.Strokes[1].SideColors[3], BlueGrey));
	TestTrue(TEXT("Shadows are left alone"), Desc.Shadows[0].Color == FLinearColor::Red);

	// A state's adjustment lands on top of the appearance's own.
	FPrismResolvedColorAdjust Lighter;
	Lighter.Brightness = 0.5f;
	Appearance.Resolve(nullptr, Lighter, Desc);
	TestTrue(TEXT("A state adjustment combines with the appearance's"), PrismTests::NearlyEqual(Desc.Fills[0].Color, EncodedGrey((0.2126f + 1.f) * 0.5f)));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorAdjustLookTest, "PrismUI.ColorAdjust.Look", PrismTests::Flags)
bool FPrismColorAdjustLookTest::RunTest(const FString& Parameters)
{
	using namespace PrismColorAdjustTests;

	FPrismInteractiveLook Look;
	Look.Normal.Shape = FPrismShapeAppearance::MakeSolid(FPrismColor(EncodedGrey(0.5f)));
	Look.Selected.ColorAdjust.Brightness = FPrismScalar(0.2f);
	Look.Hovered.ColorAdjust.Brightness = FPrismScalar(0.1f);
	Look.Disabled.ColorAdjust.Brightness = FPrismScalar(-0.5f);

	FPrismVisualState State;
	Look.Resolve(EPrismWidgetState::None, nullptr, State);
	TestTrue(TEXT("At rest: no change"), PrismTests::NearlyEqual(State.Shape.Fills[0].Color, EncodedGrey(0.5f)));
	Look.Resolve(EPrismWidgetState::Hovered, nullptr, State);
	TestTrue(TEXT("Hovered: lighter"), PrismTests::NearlyEqual(State.Shape.Fills[0].Color, EncodedGrey(0.55f)));
	Look.Resolve(EPrismWidgetState::Selected | EPrismWidgetState::Hovered, nullptr, State);
	TestTrue(TEXT("Selected and hovered add up"), PrismTests::NearlyEqual(State.Shape.Fills[0].Color, EncodedGrey(0.65f)));
	Look.Resolve(EPrismWidgetState::Disabled | EPrismWidgetState::Hovered, nullptr, State);
	TestTrue(TEXT("Disabled ignores hover"), PrismTests::NearlyEqual(State.Shape.Fills[0].Color, EncodedGrey(0.25f)));

	FPrismLook Built;
	Look.BuildLook(EPrismWidgetState::Hovered, Built);
	TestTrue(TEXT("BuildLook leaves the state adjustments out"), Built.Shape.ColorAdjust.Brightness.Value == 0.f);

	// The normal shape's own adjustment also reaches fills that a state puts in place.
	Look.Normal.Shape.ColorAdjust.Saturation = 0.f;
	Look.Hovered.bOverrideFills = true;
	Look.Hovered.Fills = { FPrismFill(FPrismColor(FLinearColor::Blue)) };
	Look.Hovered.ColorAdjust = FPrismColorAdjust();
	Look.Resolve(EPrismWidgetState::Hovered, nullptr, State);
	TestTrue(TEXT("The shape's own adjustment applies to a state's fills"), PrismTests::NearlyEqual(State.Shape.Fills[0].Color, EncodedGrey(0.0722f)));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismColorAdjustWidgetTest, "PrismUI.ColorAdjust.Widget", PrismTests::Flags)
bool FPrismColorAdjustWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismColorAdjustTests;

	FPrismInteractiveLook Look;
	Look.Normal.Shape = FPrismShapeAppearance::MakeSolid(FPrismColor(EncodedGrey(0.5f)));
	Look.Hovered.ColorAdjust.Brightness = FPrismScalar(0.5f);
	Look.Transition.Duration = FPrismScalar(0.2f);

	UPrismStateShape* Widget = NewObject<UPrismStateShape>(GetTransientPackage());
	Widget->SetLook(Look);
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismShape> Shape = Widget->GetSlateShape();
		if (!TestTrue(TEXT("The widget has a Slate shape"), Shape.IsValid()))
		{
			return false;
		}
		const float Rest = EncodedGrey(0.5f).R;
		const float Hover = EncodedGrey(0.75f).R;

		Widget->SetState(EPrismWidgetState::Hovered, true, /*bAnimate*/ false);
		TestTrue(TEXT("The widget shows the hovered adjustment"), FMath::IsNearlyEqual(Shape->GetShape().Fills[0].Color.R, Hover, 0.005f));

		// The adjustment changes resolved colours, so the usual transition carries it.
		Widget->SetState(EPrismWidgetState::Hovered, false);
		TestTrue(TEXT("Leaving hover animates"), Shape->IsTransitioning());
		Shape->AdvanceTransition(0.1f);
		const float Mid = Shape->GetShape().Fills[0].Color.R;
		TestTrue(TEXT("Half way the colour is in between"), Mid < Hover - 0.005f && Mid > Rest + 0.005f);
		Shape->AdvanceTransition(10.f);
		TestTrue(TEXT("The transition ends at rest"), !Shape->IsTransitioning() && FMath::IsNearlyEqual(Shape->GetShape().Fills[0].Color.R, Rest, 0.005f));
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
