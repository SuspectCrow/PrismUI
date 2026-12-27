#include "Styles/PrismBuiltInStyles.h"

namespace PrismBuiltInStylesPrivate
{
	/** How much a white or black layer lightens or darkens a coloured button on hover and press. */
	constexpr float HoverOverlayOpacity = 0.12f;
	constexpr float PressOverlayOpacity = 0.15f;
	/** A pressed button shrinks by this much: enough to feel, too little to move its label noticeably. */
	constexpr float PressedScale = 0.98f;
	constexpr float SelectedTintOpacity = 0.16f;
	/** Thickness of the line under the selected tab. */
	constexpr float TabUnderlineWidth = 2.f;

	FPrismColor Token(const TCHAR* Name, float Opacity = 1.f)
	{
		return FPrismColor(FName(Name), Opacity);
	}

	TArray<FPrismFill> Fills(const FPrismColor& Bottom)
	{
		TArray<FPrismFill> Result;
		Result.Emplace(Bottom);
		return Result;
	}

	TArray<FPrismFill> Fills(const FPrismColor& Bottom, const FPrismColor& Overlay)
	{
		TArray<FPrismFill> Result;
		Result.Emplace(Bottom);
		Result.Emplace(Overlay);
		return Result;
	}

	FPrismStroke Stroke(const FPrismColor& Color, const TCHAR* WidthToken, float FallbackWidth, EPrismStrokeAlignment Alignment)
	{
		FPrismStroke Result(Color, FallbackWidth, Alignment);
		Result.Width = FPrismScalar(FName(WidthToken), FallbackWidth);
		return Result;
	}

	void SetFills(FPrismLookOverride& Override, TArray<FPrismFill>&& InFills)
	{
		Override.bOverrideFills = true;
		Override.Fills = MoveTemp(InFills);
	}

	void SetContentColor(FPrismLookOverride& Override, const FPrismColor& Color)
	{
		Override.bOverrideContentColor = true;
		Override.ContentColor = Color;
	}

	/** What every button variant shares: radius, press feedback, focus ring, disabled text and timing. */
	FPrismInteractiveLook MakeButtonBase(const FPrismColor& ContentColor)
	{
		FPrismInteractiveLook Look;
		Look.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Md")));
		Look.Normal.bSetContentColor = true;
		Look.Normal.ContentColor = ContentColor;

		Look.Pressed.bOverrideScale = true;
		Look.Pressed.Scale = PressedScale;

		// An added stroke, so the ring shows on top of whatever the other states draw.
		Look.Focused.AddedStrokes.Add(Stroke(Token(TEXT("Focus")), TEXT("Border.Thick"), 2.f, EPrismStrokeAlignment::Outside));

		SetContentColor(Look.Disabled, Token(TEXT("Text.Disabled")));
		Look.Disabled.bOverrideShadows = true;

		Look.Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));
		return Look;
	}

	FPrismInteractiveLook MakeButton(EPrismButtonVariant Variant)
	{
		const FPrismColor White(FLinearColor(1.f, 1.f, 1.f, HoverOverlayOpacity));
		const FPrismColor Black(FLinearColor(0.f, 0.f, 0.f, PressOverlayOpacity));

		switch (Variant)
		{
		case EPrismButtonVariant::Secondary:
		{
			FPrismInteractiveLook Look = MakeButtonBase(Token(TEXT("On.Secondary")));
			Look.Normal.Shape.Fills = Fills(Token(TEXT("Secondary")));
			SetFills(Look.Hovered, Fills(Token(TEXT("Secondary.Hover"))));
			SetFills(Look.Pressed, Fills(Token(TEXT("Secondary.Pressed"))));
			SetFills(Look.Selected, Fills(Token(TEXT("Primary"))));
			SetContentColor(Look.Selected, Token(TEXT("On.Primary")));
			SetFills(Look.Disabled, Fills(Token(TEXT("Secondary"), 0.5f)));
			return Look;
		}
		case EPrismButtonVariant::Outline:
		{
			FPrismInteractiveLook Look = MakeButtonBase(Token(TEXT("Text.Primary")));
			Look.Normal.Shape.Strokes.Add(Stroke(Token(TEXT("Border.Strong")), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));
			SetFills(Look.Hovered, Fills(Token(TEXT("Surface.Hover"))));
			SetFills(Look.Pressed, Fills(Token(TEXT("Secondary.Pressed"))));
			SetFills(Look.Selected, Fills(Token(TEXT("Primary"), SelectedTintOpacity)));
			Look.Selected.bOverrideStrokes = true;
			Look.Selected.Strokes.Add(Stroke(Token(TEXT("Primary")), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));
			Look.Disabled.bOverrideStrokes = true;
			Look.Disabled.Strokes.Add(Stroke(Token(TEXT("Border")), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));
			return Look;
		}
		case EPrismButtonVariant::Ghost:
		{
			FPrismInteractiveLook Look = MakeButtonBase(Token(TEXT("Text.Primary")));
			SetFills(Look.Hovered, Fills(Token(TEXT("Surface.Hover"))));
			SetFills(Look.Pressed, Fills(Token(TEXT("Secondary.Pressed"))));
			SetFills(Look.Selected, Fills(Token(TEXT("Primary"), SelectedTintOpacity)));
			return Look;
		}
		case EPrismButtonVariant::Tab:
		{
			FPrismInteractiveLook Look = MakeButtonBase(Token(TEXT("Text.Secondary")));
			// Tabs sit on a shared line, so they are square and the selected one is marked on that line.
			Look.Normal.Shape.CornerRadius = FPrismCornerRadius(0.f);
			Look.Pressed.bOverrideScale = false;
			SetFills(Look.Hovered, Fills(Token(TEXT("Surface.Hover"))));
			SetContentColor(Look.Hovered, Token(TEXT("Text.Primary")));
			SetFills(Look.Pressed, Fills(Token(TEXT("Secondary.Pressed"))));
			FPrismStroke Underline = Stroke(Token(TEXT("Primary")), TEXT("Border.Thick"), TabUnderlineWidth, EPrismStrokeAlignment::Inside);
			Underline.bPerSideWidth = true;
			Underline.SideWidths = FMargin(0.f, 0.f, 0.f, TabUnderlineWidth);
			Look.Selected.bOverrideStrokes = true;
			Look.Selected.Strokes.Add(Underline);
			SetContentColor(Look.Selected, Token(TEXT("Primary")));
			return Look;
		}
		case EPrismButtonVariant::Danger:
		{
			FPrismInteractiveLook Look = MakeButtonBase(Token(TEXT("On.Primary")));
			Look.Normal.Shape.Fills = Fills(Token(TEXT("Error")));
			SetFills(Look.Hovered, Fills(Token(TEXT("Error")), White));
			SetFills(Look.Pressed, Fills(Token(TEXT("Error")), Black));
			SetFills(Look.Selected, Fills(Token(TEXT("Error")), Black));
			SetFills(Look.Disabled, Fills(Token(TEXT("Secondary"), 0.5f)));
			return Look;
		}
		default:
		{
			FPrismInteractiveLook Look = MakeButtonBase(Token(TEXT("On.Primary")));
			Look.Normal.Shape.Fills = Fills(Token(TEXT("Primary")));
			SetFills(Look.Hovered, Fills(Token(TEXT("Primary.Hover"))));
			SetFills(Look.Pressed, Fills(Token(TEXT("Primary.Pressed"))));
			SetFills(Look.Selected, Fills(Token(TEXT("Primary.Pressed"))));
			SetFills(Look.Disabled, Fills(Token(TEXT("Secondary"), 0.5f)));
			return Look;
		}
		}
	}
}

namespace PrismBuiltInStylesPrivate
{
	/** A check box and a radio button are the size of a medium icon; a switch is a little under twice as wide. */
	constexpr double IndicatorSize = 20.0;
	constexpr double SwitchWidth = 36.0;
	constexpr double ChevronSize = 16.0;

	FPrismInteractiveLook MakeIndicator(EPrismIndicatorKind Kind)
	{
		FPrismInteractiveLook Look;
		if (Kind == EPrismIndicatorKind::Chevron)
		{
			// No box at all: only the arrow head, in the colour of secondary text.
			Look.Normal.bSetContentColor = true;
			Look.Normal.ContentColor = Token(TEXT("Text.Secondary"));
			SetContentColor(Look.Disabled, Token(TEXT("Text.Disabled")));
			Look.Transition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));
			return Look;
		}

		Look.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(Kind == EPrismIndicatorKind::Check ? TEXT("Radius.Sm") : TEXT("Radius.Full")));
		Look.Normal.bSetContentColor = true;
		Look.Normal.ContentColor = Token(TEXT("On.Primary"));

		if (Kind == EPrismIndicatorKind::Switch)
		{
			// A filled track in both positions: grey when off, the primary colour when on.
			Look.Normal.Shape.Fills = Fills(Token(TEXT("Border.Strong")));
			SetFills(Look.Hovered, Fills(Token(TEXT("Border.Strong")), FPrismColor(FLinearColor(1.f, 1.f, 1.f, HoverOverlayOpacity))));
			SetFills(Look.Selected, Fills(Token(TEXT("Primary"))));
		}
		else
		{
			// An empty bordered box when off, filled with the primary colour when on.
			Look.Normal.Shape.Fills = Fills(Token(TEXT("Surface")));
			Look.Normal.Shape.Strokes.Add(Stroke(Token(TEXT("Border.Strong")), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));
			Look.Hovered.bOverrideStrokes = true;
			Look.Hovered.Strokes.Add(Stroke(Token(TEXT("Primary")), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));
			SetFills(Look.Selected, Fills(Token(TEXT("Primary"))));
			Look.Selected.bOverrideStrokes = true;
		}

		Look.Focused.AddedStrokes.Add(Stroke(Token(TEXT("Focus")), TEXT("Border.Thick"), 2.f, EPrismStrokeAlignment::Outside));

		SetFills(Look.Disabled, Fills(Token(TEXT("Secondary"), 0.5f)));
		SetContentColor(Look.Disabled, Token(TEXT("Text.Disabled")));
		Look.Disabled.bOverrideStrokes = true;
		if (Kind != EPrismIndicatorKind::Switch)
		{
			Look.Disabled.Strokes.Add(Stroke(Token(TEXT("Border")), TEXT("Border.Thin"), 1.f, EPrismStrokeAlignment::Inside));
		}

		Look.Transition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));
		return Look;
	}
}

const FPrismInteractiveLook& PrismBuiltInStyles::GetIndicatorLook(EPrismIndicatorKind Kind)
{
	using namespace PrismBuiltInStylesPrivate;

	static const FPrismInteractiveLook Looks[] =
	{
		MakeIndicator(EPrismIndicatorKind::Check),
		MakeIndicator(EPrismIndicatorKind::Radio),
		MakeIndicator(EPrismIndicatorKind::Switch),
		MakeIndicator(EPrismIndicatorKind::Chevron)
	};
	const int32 Index = static_cast<int32>(Kind);
	return Looks[FMath::Clamp(Index, 0, static_cast<int32>(UE_ARRAY_COUNT(Looks)) - 1)];
}

FVector2D PrismBuiltInStyles::GetIndicatorSize(EPrismIndicatorKind Kind)
{
	using namespace PrismBuiltInStylesPrivate;
	if (Kind == EPrismIndicatorKind::Chevron)
	{
		return FVector2D(ChevronSize, ChevronSize);
	}
	return FVector2D(Kind == EPrismIndicatorKind::Switch ? SwitchWidth : IndicatorSize, IndicatorSize);
}

const FPrismInteractiveLook& PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant Variant)
{
	using namespace PrismBuiltInStylesPrivate;

	static const FPrismInteractiveLook Looks[] =
	{
		MakeButton(EPrismButtonVariant::Primary),
		MakeButton(EPrismButtonVariant::Secondary),
		MakeButton(EPrismButtonVariant::Outline),
		MakeButton(EPrismButtonVariant::Ghost),
		MakeButton(EPrismButtonVariant::Danger),
		MakeButton(EPrismButtonVariant::Tab)
	};
	const int32 Index = static_cast<int32>(Variant);
	return Looks[FMath::Clamp(Index, 0, static_cast<int32>(UE_ARRAY_COUNT(Looks)) - 1)];
}

FPrismControlMetrics PrismBuiltInStyles::GetControlMetrics(EPrismControlSize Size)
{
	FPrismControlMetrics Metrics;
	switch (Size)
	{
	case EPrismControlSize::Small:
		Metrics.HeightToken = TEXT("Control.Height.Sm");
		Metrics.FallbackHeight = 32.f;
		Metrics.Padding = FMargin(12.f, 0.f);
		Metrics.Typography = TEXT("Label.Small");
		Metrics.IconToken = TEXT("Icon.Sm");
		Metrics.FallbackIconSize = 16.f;
		break;
	case EPrismControlSize::Large:
		Metrics.HeightToken = TEXT("Control.Height.Lg");
		Metrics.FallbackHeight = 48.f;
		Metrics.Padding = FMargin(20.f, 0.f);
		Metrics.Typography = TEXT("Label.Large");
		Metrics.IconToken = TEXT("Icon.Lg");
		Metrics.FallbackIconSize = 24.f;
		break;
	default:
		Metrics.HeightToken = TEXT("Control.Height.Md");
		Metrics.FallbackHeight = 40.f;
		Metrics.Padding = FMargin(16.f, 0.f);
		Metrics.Typography = TEXT("Label.Medium");
		Metrics.IconToken = TEXT("Icon.Md");
		Metrics.FallbackIconSize = 20.f;
		break;
	}
	return Metrics;
}

const FPrismInteractiveLook& PrismBuiltInStyles::GetLinkLook()
{
	using namespace PrismBuiltInStylesPrivate;

	static const FPrismInteractiveLook Look = []
	{
		// No fill: a link is coloured text. The radius only rounds the focus ring.
		FPrismInteractiveLook Result;
		Result.Normal.Shape.CornerRadius = FPrismCornerRadius(FName(TEXT("Radius.Sm")));
		Result.Normal.bSetContentColor = true;
		Result.Normal.ContentColor = Token(TEXT("Primary"));
		SetContentColor(Result.Hovered, Token(TEXT("Primary.Hover")));
		SetContentColor(Result.Pressed, Token(TEXT("Primary.Pressed")));
		Result.Focused.AddedStrokes.Add(Stroke(Token(TEXT("Focus")), TEXT("Border.Thick"), 2.f, EPrismStrokeAlignment::Outside));
		Result.Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));
		return Result;
	}();
	return Look;
}
