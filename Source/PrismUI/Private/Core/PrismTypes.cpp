#include "Core/PrismTypes.h"

#include "Core/PrismColorMath.h"
#include "Core/PrismTheme.h"
#include "Rendering/PrismShapeDesc.h"
#include "Styles/PrismGradientPreset.h"

namespace PrismTypesPrivate
{
	/** Rec. 709 weights. Applied to sRGB-encoded values they give luma, the grey that keeps a colour's lightness. */
	constexpr float LumaR = 0.2126f;
	constexpr float LumaG = 0.7152f;
	constexpr float LumaB = 0.0722f;

	FLinearColor LerpRGB(const FLinearColor& A, const FLinearColor& B, float Alpha)
	{
		return FLinearColor(FMath::Lerp(A.R, B.R, Alpha), FMath::Lerp(A.G, B.G, Alpha), FMath::Lerp(A.B, B.B, Alpha), A.A);
	}

	bool HasHueShift(float HueShift)
	{
		return !FMath::IsNearlyZero(FMath::Fmod(HueShift, 360.f));
	}

	/** Every colour a paint draws: a solid colour, an image's tint or a gradient's stops. */
	void ApplyToPaint(const FPrismResolvedColorAdjust& Adjust, FPrismPaint& Paint)
	{
		if (Paint.Type == EPrismFillType::Solid || Paint.Type == EPrismFillType::Image)
		{
			Paint.Color = Adjust.Apply(Paint.Color);
			return;
		}
		for (FPrismPaintStop& Stop : Paint.Stops)
		{
			Stop.Color = Adjust.Apply(Stop.Color);
		}
	}

	/** The shared colours a gradient draws: the theme's gradient, else the preset picked on it. Null: its own stops. */
	const UPrismGradientPreset* FindPreset(FName GradientToken, const UPrismGradientPreset* Preset, const UPrismTheme* Theme)
	{
		if (!GradientToken.IsNone() && Theme)
		{
			const TSoftObjectPtr<UPrismGradientPreset>* Entry = Theme->FindGradient(GradientToken);
			// Not loaded yet: the theme's load tells its widgets when it arrives.
			if (const UPrismGradientPreset* Named = Entry ? Entry->Get() : nullptr)
			{
				return Named;
			}
		}
		return Preset;
	}

	/** A gradient's stops with their tokens resolved and their alpha multiplied, sorted by position. */
	void ResolveStops(TConstArrayView<FPrismGradientStop> Stops, const UPrismTheme* Theme, float Opacity, FPrismPaint& OutPaint)
	{
		OutPaint.Stops.Reserve(Stops.Num());
		for (const FPrismGradientStop& Stop : Stops)
		{
			FPrismPaintStop Resolved;
			Resolved.Position = Stop.Position;
			Resolved.Color = Stop.Color.Resolve(Theme);
			Resolved.Color.A *= Opacity;
			OutPaint.Stops.Add(Resolved);
		}
		OutPaint.Stops.StableSort([](const FPrismPaintStop& A, const FPrismPaintStop& B) { return A.Position < B.Position; });
	}
}

FLinearColor FPrismColor::Resolve(const UPrismTheme* Theme) const
{
	FLinearColor Result = Value;
	if (!Token.IsNone() && Theme)
	{
		Theme->FindColor(Token, Result);
	}
	Result.A *= Opacity;
	return Result;
}

float FPrismScalar::Resolve(const UPrismTheme* Theme) const
{
	float Result = Value;
	if (!Token.IsNone() && Theme)
	{
		Theme->FindNumber(Token, Result);
	}
	return Result;
}

bool FPrismResolvedColorAdjust::IsIdentity() const
{
	return Brightness == 0.f && Saturation == 1.f && !PrismTypesPrivate::HasHueShift(HueShift) && TintAmount <= 0.f;
}

void FPrismResolvedColorAdjust::Combine(const FPrismResolvedColorAdjust& Later)
{
	Brightness = FMath::Clamp(Brightness + Later.Brightness, -1.f, 1.f);
	Saturation *= Later.Saturation;
	HueShift += Later.HueShift;
	if (Later.TintAmount > 0.f)
	{
		Tint = Later.Tint;
		TintAmount = Later.TintAmount;
	}
}

FLinearColor FPrismResolvedColorAdjust::Apply(const FLinearColor& Color) const
{
	using namespace PrismColorMath;
	using namespace PrismTypesPrivate;

	if (IsIdentity())
	{
		return Color;
	}

	FLinearColor Encoded(LinearToSRGB(Color.R), LinearToSRGB(Color.G), LinearToSRGB(Color.B), Color.A);

	if (HasHueShift(HueShift))
	{
		// The engine's HSV conversion is plain arithmetic on whatever values it gets, so it works on encoded ones.
		FLinearColor HSV = Encoded.LinearRGBToHSV();
		HSV.R += HueShift;
		Encoded = HSV.HSVToLinearRGB();
	}

	if (Saturation != 1.f)
	{
		const float Luma = Encoded.R * LumaR + Encoded.G * LumaG + Encoded.B * LumaB;
		Encoded = LerpRGB(FLinearColor(Luma, Luma, Luma, Encoded.A), Encoded, FMath::Max(Saturation, 0.f));
	}

	if (Brightness > 0.f)
	{
		Encoded = LerpRGB(Encoded, FLinearColor::White, FMath::Min(Brightness, 1.f));
	}
	else if (Brightness < 0.f)
	{
		Encoded = LerpRGB(Encoded, FLinearColor::Black, FMath::Min(-Brightness, 1.f));
	}

	if (TintAmount > 0.f)
	{
		const FLinearColor EncodedTint(LinearToSRGB(Tint.R), LinearToSRGB(Tint.G), LinearToSRGB(Tint.B), 1.f);
		Encoded = LerpRGB(Encoded, EncodedTint, FMath::Min(TintAmount, 1.f));
	}

	return FLinearColor(SRGBToLinear(Encoded.R), SRGBToLinear(Encoded.G), SRGBToLinear(Encoded.B), Color.A);
}

FPrismResolvedColorAdjust FPrismColorAdjust::Resolve(const UPrismTheme* Theme) const
{
	FPrismResolvedColorAdjust Resolved;
	Resolved.Brightness = FMath::Clamp(Brightness.Resolve(Theme), -1.f, 1.f);
	Resolved.Saturation = FMath::Max(Saturation, 0.f);
	Resolved.HueShift = HueShift;
	const FLinearColor TintColor = Tint.Resolve(Theme);
	Resolved.Tint = FLinearColor(TintColor.R, TintColor.G, TintColor.B, 1.f);
	Resolved.TintAmount = FMath::Clamp(TintAmount, 0.f, 1.f) * FMath::Clamp(TintColor.A, 0.f, 1.f);
	return Resolved;
}

FVector4f FPrismCornerRadius::Resolve(const UPrismTheme* Theme) const
{
	float TokenValue = 0.f;
	const bool bHasToken = !Token.IsNone() && Theme && Theme->FindNumber(Token, TokenValue);
	return CornerTokens.Resolve(Theme, bHasToken ? FVector4f(TokenValue, TokenValue, TokenValue, TokenValue) : FVector4f(Radii));
}

FMargin FPrismPadding::Resolve(const UPrismTheme* Theme) const
{
	float TokenValue = 0.f;
	const bool bHasToken = !Token.IsNone() && Theme && Theme->FindNumber(Token, TokenValue);
	return SideTokens.Resolve(Theme, bHasToken ? FMargin(TokenValue) : Values);
}

FPrismFill FPrismFill::MakeLinearGradient(float AngleDegrees, const FPrismColor& From, const FPrismColor& To)
{
	FPrismFill Fill;
	Fill.Type = EPrismFillType::LinearGradient;
	Fill.Angle = AngleDegrees;
	Fill.Stops.Emplace(0.f, From);
	Fill.Stops.Emplace(1.f, To);
	return Fill;
}

bool FPrismFill::Resolve(const UPrismTheme* Theme, FPrismPaint& OutPaint) const
{
	if (!bVisible || Opacity <= 0.f)
	{
		return false;
	}

	OutPaint = FPrismPaint();
	OutPaint.Type = Type;

	switch (Type)
	{
	case EPrismFillType::Solid:
		OutPaint.Color = Color.Resolve(Theme);
		OutPaint.Color.A *= Opacity;
		break;

	case EPrismFillType::Image:
		if (Image.GetResourceObject() == nullptr && Image.GetResourceName().IsNone())
		{
			return false;
		}
		OutPaint.Color = Color.Resolve(Theme) * Image.TintColor.GetSpecifiedColor();
		OutPaint.Color.A *= Opacity;
		OutPaint.Brush = MakeShared<FSlateBrush>(Image);
		OutPaint.ImageFit = ImageFit;
		if (ImageFit == EPrismImageFit::NineSlice)
		{
			OutPaint.Slice = FMargin(FMath::Max(Slice.Left, 0.f), FMath::Max(Slice.Top, 0.f), FMath::Max(Slice.Right, 0.f), FMath::Max(Slice.Bottom, 0.f));
		}
		break;

	default:
	{
		const UPrismGradientPreset* Shared = PrismTypesPrivate::FindPreset(GradientToken, Preset, Theme);
		const TArray<FPrismGradientStop>& ActiveStops = Shared ? Shared->Stops : Stops;
		if (ActiveStops.Num() == 0)
		{
			return false;
		}
		OutPaint.AngleDegrees = Angle;
		OutPaint.Center = FVector2f(Center);
		OutPaint.Radius = FVector2f(Radius);
		OutPaint.bInterpolateInSRGB = Shared ? Shared->bBlendLikeFigma : bBlendLikeFigma;
		PrismTypesPrivate::ResolveStops(ActiveStops, Theme, Opacity, OutPaint);
		break;
	}
	}

	OutPaint.Padding = Padding.Resolve(Theme);
	OutPaint.bHasCornerRadii = bOverrideCornerRadius;
	if (bOverrideCornerRadius)
	{
		OutPaint.CornerRadii = CornerRadius.Resolve(Theme);
	}
	return OutPaint.IsVisible();
}

FPrismGradient::FPrismGradient()
{
	Stops.Emplace(0.f, FPrismColor(FLinearColor::Black));
	Stops.Emplace(1.f, FPrismColor(FLinearColor::White));
}

bool FPrismGradient::Resolve(const UPrismTheme* Theme, FPrismPaint& OutPaint) const
{
	OutPaint = FPrismPaint();
	const UPrismGradientPreset* Shared = PrismTypesPrivate::FindPreset(GradientToken, Preset, Theme);
	const TArray<FPrismGradientStop>& ActiveStops = Shared ? Shared->Stops : Stops;
	if (ActiveStops.Num() == 0)
	{
		return false;
	}
	switch (Type)
	{
	case EPrismGradientType::Radial:
		OutPaint.Type = EPrismFillType::RadialGradient;
		break;
	case EPrismGradientType::Angular:
		OutPaint.Type = EPrismFillType::AngularGradient;
		break;
	default:
		OutPaint.Type = EPrismFillType::LinearGradient;
		break;
	}
	OutPaint.AngleDegrees = Angle;
	OutPaint.Center = FVector2f(Center);
	OutPaint.Radius = FVector2f(Radius);
	OutPaint.bInterpolateInSRGB = Shared ? Shared->bBlendLikeFigma : bBlendLikeFigma;
	// A transparent gradient is still drawn: it hides the letters, as a transparent colour would.
	PrismTypesPrivate::ResolveStops(ActiveStops, Theme, 1.f, OutPaint);
	return true;
}

bool FPrismStroke::Resolve(const UPrismTheme* Theme, FPrismStrokeLayer& OutStroke) const
{
	if (!bVisible || Opacity <= 0.f)
	{
		return false;
	}

	OutStroke = FPrismStrokeLayer();
	OutStroke.Alignment = Alignment;
	OutStroke.Widths = bPerSideWidth ? SideWidthTokens.Resolve(Theme, SideWidths) : FMargin(Width.Resolve(Theme));
	if (bDashed && !bPerSideWidth)
	{
		OutStroke.Dash = FMath::Max(Dash, 0.f);
		OutStroke.Gap = FMath::Max(Gap, 0.f);
		OutStroke.bRoundCaps = bRoundCaps;
	}

	if (bPerSideColor)
	{
		OutStroke.bPerSideColors = true;
		const FPrismColor* Sides[4] = { &LeftColor, &TopColor, &RightColor, &BottomColor };
		for (int32 Side = 0; Side < 4; ++Side)
		{
			OutStroke.SideColors[Side] = Sides[Side]->Resolve(Theme);
			OutStroke.SideColors[Side].A *= Opacity;
		}
	}
	else
	{
		FPrismFill PaintWithOpacity = Paint;
		PaintWithOpacity.Opacity *= Opacity;
		if (!PaintWithOpacity.Resolve(Theme, OutStroke.Paint))
		{
			return false;
		}
	}

	return OutStroke.IsVisible();
}

bool FPrismShadow::Resolve(const UPrismTheme* Theme, FPrismShadowLayer& OutShadow) const
{
	if (!bVisible)
	{
		return false;
	}
	OutShadow.bInner = Type == EPrismShadowType::Inner;
	OutShadow.Offset = FVector2f(Offset);
	OutShadow.Blur = FMath::Max(Blur, 0.f);
	OutShadow.Spread = Spread;
	OutShadow.Color = Color.Resolve(Theme);
	return OutShadow.IsVisible();
}

FPrismShapeAppearance FPrismShapeAppearance::MakeSolid(const FPrismColor& Color, const FPrismCornerRadius& InCornerRadius)
{
	FPrismShapeAppearance Appearance;
	Appearance.Fills.Emplace(Color);
	Appearance.CornerRadius = InCornerRadius;
	return Appearance;
}

void FPrismShapeAppearance::Resolve(const UPrismTheme* Theme, FPrismShapeDesc& OutDesc) const
{
	Resolve(Theme, FPrismResolvedColorAdjust(), OutDesc);
}

void FPrismShapeAppearance::Resolve(const UPrismTheme* Theme, const FPrismResolvedColorAdjust& StateAdjust, FPrismShapeDesc& OutDesc) const
{
	OutDesc = FPrismShapeDesc();
	OutDesc.CornerRadii = CornerRadius.Resolve(Theme);
	OutDesc.bCutCorners = CornerShape == EPrismCornerShape::Cut;
	OutDesc.CornerSmoothing = CornerShape == EPrismCornerShape::Smooth ? FMath::Clamp(CornerSmoothing, 0.f, 1.f) : 0.f;
	OutDesc.BackgroundBlur = FMath::Max(BackgroundBlur, 0.f);
	OutDesc.Opacity = FMath::Clamp(Opacity, 0.f, 1.f);
	OutDesc.bShadowsBehindTransparentFill = bShowShadowBehindTransparentAreas;

	for (const FPrismFill& Fill : Fills)
	{
		FPrismPaint Paint;
		if (Fill.Resolve(Theme, Paint))
		{
			OutDesc.Fills.Add(MoveTemp(Paint));
		}
	}

	for (const FPrismStroke& Stroke : Strokes)
	{
		FPrismStrokeLayer Layer;
		if (Stroke.Resolve(Theme, Layer))
		{
			OutDesc.Strokes.Add(MoveTemp(Layer));
		}
	}

	// The first shadow is the top one, so explicit shadows come before the preset's layers.
	for (const FPrismShadow& Shadow : Shadows)
	{
		FPrismShadowLayer Layer;
		if (Shadow.Resolve(Theme, Layer))
		{
			OutDesc.Shadows.Add(Layer);
		}
	}
	if (!ShadowPreset.IsNone() && Theme)
	{
		if (const FPrismShadowPreset* Preset = Theme->FindShadow(ShadowPreset))
		{
			for (const FPrismShadow& Shadow : Preset->Layers)
			{
				FPrismShadowLayer Layer;
				if (Shadow.Resolve(Theme, Layer))
				{
					OutDesc.Shadows.Add(Layer);
				}
			}
		}
	}

	FPrismResolvedColorAdjust Adjust = ColorAdjust.Resolve(Theme);
	Adjust.Combine(StateAdjust);
	if (!Adjust.IsIdentity())
	{
		for (FPrismPaint& Paint : OutDesc.Fills)
		{
			PrismTypesPrivate::ApplyToPaint(Adjust, Paint);
		}
		for (FPrismStrokeLayer& Stroke : OutDesc.Strokes)
		{
			PrismTypesPrivate::ApplyToPaint(Adjust, Stroke.Paint);
			if (Stroke.bPerSideColors)
			{
				for (FLinearColor& SideColor : Stroke.SideColors)
				{
					SideColor = Adjust.Apply(SideColor);
				}
			}
		}
	}
}

FVector2D FPrismSizeConstraints::Apply(FVector2D ContentSize) const
{
	FVector2D Result = ContentSize;
	if (bOverrideWidth)
	{
		Result.X = Width;
	}
	if (bOverrideHeight)
	{
		Result.Y = Height;
	}

	if (bOverrideAspectRatio && AspectRatio > 0.f)
	{
		if (bOverrideWidth && !bOverrideHeight)
		{
			Result.Y = Result.X / AspectRatio;
		}
		else if (bOverrideHeight && !bOverrideWidth)
		{
			Result.X = Result.Y * AspectRatio;
		}
		else if (!bOverrideWidth && !bOverrideHeight)
		{
			// Neither side is fixed: grow the short side so the content still fits.
			if (Result.Y > 0.0 && Result.X / Result.Y < AspectRatio)
			{
				Result.X = Result.Y * AspectRatio;
			}
			else
			{
				Result.Y = Result.X / AspectRatio;
			}
		}
	}

	if (bOverrideMinWidth)
	{
		Result.X = FMath::Max(Result.X, static_cast<double>(MinWidth));
	}
	if (bOverrideMinHeight)
	{
		Result.Y = FMath::Max(Result.Y, static_cast<double>(MinHeight));
	}
	if (bOverrideMaxWidth)
	{
		Result.X = FMath::Min(Result.X, static_cast<double>(MaxWidth));
	}
	if (bOverrideMaxHeight)
	{
		Result.Y = FMath::Min(Result.Y, static_cast<double>(MaxHeight));
	}
	return Result;
}

bool FPrismSizeConstraints::operator==(const FPrismSizeConstraints& Other) const
{
	return bOverrideWidth == Other.bOverrideWidth && Width == Other.Width
		&& bOverrideHeight == Other.bOverrideHeight && Height == Other.Height
		&& bOverrideMinWidth == Other.bOverrideMinWidth && MinWidth == Other.MinWidth
		&& bOverrideMinHeight == Other.bOverrideMinHeight && MinHeight == Other.MinHeight
		&& bOverrideMaxWidth == Other.bOverrideMaxWidth && MaxWidth == Other.MaxWidth
		&& bOverrideMaxHeight == Other.bOverrideMaxHeight && MaxHeight == Other.MaxHeight
		&& bOverrideAspectRatio == Other.bOverrideAspectRatio && AspectRatio == Other.AspectRatio;
}
