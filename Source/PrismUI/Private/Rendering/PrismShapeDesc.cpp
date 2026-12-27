#include "Rendering/PrismShapeDesc.h"

#include "Core/PrismColorMath.h"

namespace PrismShapeDescPrivate
{
	/** Gradients that match Figma are blended on sRGB-encoded values. */
	FLinearColor LerpSRGB(const FLinearColor& A, const FLinearColor& B, float Alpha)
	{
		using namespace PrismColorMath;
		return FLinearColor(
			SRGBToLinear(FMath::Lerp(LinearToSRGB(A.R), LinearToSRGB(B.R), Alpha)),
			SRGBToLinear(FMath::Lerp(LinearToSRGB(A.G), LinearToSRGB(B.G), Alpha)),
			SRGBToLinear(FMath::Lerp(LinearToSRGB(A.B), LinearToSRGB(B.B), Alpha)),
			FMath::Lerp(A.A, B.A, Alpha));
	}

	FLinearColor LerpColor(const FLinearColor& A, const FLinearColor& B, float Alpha)
	{
		// A fully transparent end has no meaningful hue: keep the other end's colour so a fade does not pass through
		// black (or whatever RGB the transparent colour happened to carry).
		if (A.A <= 0.f)
		{
			return FLinearColor(B.R, B.G, B.B, B.A * Alpha);
		}
		if (B.A <= 0.f)
		{
			return FLinearColor(A.R, A.G, A.B, A.A * (1.f - Alpha));
		}
		return FMath::Lerp(A, B, Alpha);
	}

	FMargin LerpMargin(const FMargin& A, const FMargin& B, float Alpha)
	{
		return FMargin(
			FMath::Lerp(A.Left, B.Left, Alpha),
			FMath::Lerp(A.Top, B.Top, Alpha),
			FMath::Lerp(A.Right, B.Right, Alpha),
			FMath::Lerp(A.Bottom, B.Bottom, Alpha));
	}

	/** Two paints show the same image when they share a brush or their brushes are equal. */
	bool IsSameBrush(const TSharedPtr<const FSlateBrush>& A, const TSharedPtr<const FSlateBrush>& B)
	{
		return A == B || (A.IsValid() && B.IsValid() && *A == *B);
	}

	/** Interpolates two layer lists; a layer missing on one side fades from or to its transparent twin. */
	template <typename LayerType, typename ArrayType>
	void LerpLayers(const ArrayType& A, const ArrayType& B, float Alpha, ArrayType& Out)
	{
		const int32 Num = FMath::Max(A.Num(), B.Num());
		Out.Reset(Num);
		for (int32 Index = 0; Index < Num; ++Index)
		{
			if (A.IsValidIndex(Index) && B.IsValidIndex(Index))
			{
				Out.Add(LayerType::Lerp(A[Index], B[Index], Alpha));
			}
			else if (A.IsValidIndex(Index))
			{
				Out.Add(LayerType::Lerp(A[Index], A[Index].AsTransparent(), Alpha));
			}
			else
			{
				Out.Add(LayerType::Lerp(B[Index].AsTransparent(), B[Index], Alpha));
			}
		}
	}
}

FPrismPaint FPrismPaint::MakeSolid(const FLinearColor& InColor)
{
	FPrismPaint Paint;
	Paint.Type = EPrismFillType::Solid;
	Paint.Color = InColor;
	return Paint;
}

bool FPrismPaint::IsVisible() const
{
	switch (Type)
	{
	case EPrismFillType::Solid:
		return Color.A > 0.f;
	case EPrismFillType::Image:
		return Brush.IsValid() && Color.A > 0.f;
	default:
		for (const FPrismPaintStop& Stop : Stops)
		{
			if (Stop.Color.A > 0.f)
			{
				return true;
			}
		}
		return false;
	}
}

bool FPrismPaint::IsOpaque() const
{
	switch (Type)
	{
	case EPrismFillType::Solid:
		return Color.A >= 1.f;
	case EPrismFillType::Image:
		// The texture's own alpha is unknown here.
		return false;
	default:
		for (const FPrismPaintStop& Stop : Stops)
		{
			if (Stop.Color.A < 1.f)
			{
				return false;
			}
		}
		return Stops.Num() > 0;
	}
}

FLinearColor FPrismPaint::EvaluateStops(float T) const
{
	const int32 NumStops = Stops.Num();
	if (NumStops == 0)
	{
		return FLinearColor::Transparent;
	}
	if (NumStops == 1 || T <= Stops[0].Position)
	{
		return Stops[0].Color;
	}
	if (T >= Stops[NumStops - 1].Position)
	{
		return Stops[NumStops - 1].Color;
	}
	for (int32 Index = 1; Index < NumStops; ++Index)
	{
		const FPrismPaintStop& Next = Stops[Index];
		if (T <= Next.Position)
		{
			const FPrismPaintStop& Prev = Stops[Index - 1];
			const float Span = Next.Position - Prev.Position;
			const float Alpha = Span > UE_SMALL_NUMBER ? (T - Prev.Position) / Span : 1.f;
			return bInterpolateInSRGB
				? PrismShapeDescPrivate::LerpSRGB(Prev.Color, Next.Color, Alpha)
				: FMath::Lerp(Prev.Color, Next.Color, Alpha);
		}
	}
	return Stops[NumStops - 1].Color;
}

float FPrismPaint::LinearT(FVector2f LocalPosition, FVector2f ShapeSize) const
{
	// CSS gradient line: it runs through the centre, and its length is chosen so that the 0 and 1 stops land exactly
	// on the corners the line points away from and towards.
	const float Radians = FMath::DegreesToRadians(AngleDegrees);
	const FVector2f Direction(FMath::Sin(Radians), -FMath::Cos(Radians));
	const float Length = FMath::Abs(ShapeSize.X * Direction.X) + FMath::Abs(ShapeSize.Y * Direction.Y);
	if (Length <= UE_SMALL_NUMBER)
	{
		return 0.f;
	}
	return FVector2f::DotProduct(LocalPosition - ShapeSize * 0.5f, Direction) / Length + 0.5f;
}

float FPrismPaint::RadialT(FVector2f LocalPosition, FVector2f ShapeSize) const
{
	const FVector2f RadiusUnits(FMath::Max(Radius.X * ShapeSize.X, UE_KINDA_SMALL_NUMBER), FMath::Max(Radius.Y * ShapeSize.Y, UE_KINDA_SMALL_NUMBER));
	const FVector2f Delta = (LocalPosition - Center * ShapeSize) / RadiusUnits;
	return Delta.Size();
}

float FPrismPaint::AngularT(FVector2f LocalPosition, FVector2f ShapeSize) const
{
	const FVector2f Delta = LocalPosition - Center * ShapeSize;
	if (Delta.IsNearlyZero())
	{
		return 0.f;
	}
	// Clockwise from "up" in a y-down space.
	const float Turns = FMath::Atan2(Delta.X, -Delta.Y) / UE_TWO_PI - AngleDegrees / 360.f;
	return Turns - FMath::FloorToFloat(Turns);
}

FLinearColor FPrismPaint::Evaluate(FVector2f LocalPosition, FVector2f ShapeSize) const
{
	switch (Type)
	{
	case EPrismFillType::LinearGradient:
		return EvaluateStops(LinearT(LocalPosition, ShapeSize));
	case EPrismFillType::RadialGradient:
		return EvaluateStops(RadialT(LocalPosition, ShapeSize));
	case EPrismFillType::AngularGradient:
		return EvaluateStops(AngularT(LocalPosition, ShapeSize));
	default:
		return Color;
	}
}

FPrismPaint FPrismPaint::WithOpacity(float Opacity) const
{
	FPrismPaint Result = *this;
	Result.Color.A *= Opacity;
	for (FPrismPaintStop& Stop : Result.Stops)
	{
		Stop.Color.A *= Opacity;
	}
	return Result;
}

bool FPrismPaint::HasOwnGeometry() const
{
	return bHasCornerRadii || Padding != FMargin(0.f);
}

FPrismPaint FPrismPaint::Lerp(const FPrismPaint& A, const FPrismPaint& B, float Alpha)
{
	FPrismPaint Result = LerpLook(A, B, Alpha);
	if (Alpha <= 0.f || Alpha >= 1.f)
	{
		// LerpLook returned A or B whole, padding and corners included.
		return Result;
	}
	Result.Padding = FMargin(FMath::Lerp(A.Padding.Left, B.Padding.Left, Alpha), FMath::Lerp(A.Padding.Top, B.Padding.Top, Alpha),
		FMath::Lerp(A.Padding.Right, B.Padding.Right, Alpha), FMath::Lerp(A.Padding.Bottom, B.Padding.Bottom, Alpha));
	if (A.bHasCornerRadii && B.bHasCornerRadii)
	{
		Result.bHasCornerRadii = true;
		Result.CornerRadii = FMath::Lerp(A.CornerRadii, B.CornerRadii, Alpha);
	}
	else
	{
		// The shape's own corners are not known here, so a layer that gains or loses its own switches halfway.
		const FPrismPaint& Nearer = Alpha < 0.5f ? A : B;
		Result.bHasCornerRadii = Nearer.bHasCornerRadii;
		Result.CornerRadii = Nearer.CornerRadii;
	}
	return Result;
}

FPrismPaint FPrismPaint::LerpLook(const FPrismPaint& A, const FPrismPaint& B, float Alpha)
{
	using namespace PrismShapeDescPrivate;

	if (Alpha <= 0.f)
	{
		return A;
	}
	if (Alpha >= 1.f)
	{
		return B;
	}

	if (A.Type == EPrismFillType::Solid && B.Type == EPrismFillType::Solid)
	{
		return MakeSolid(LerpColor(A.Color, B.Color, Alpha));
	}

	const bool bSameGradient = A.Type == B.Type && A.Type != EPrismFillType::Image && A.Stops.Num() == B.Stops.Num();
	if (bSameGradient)
	{
		FPrismPaint Result = A;
		Result.AngleDegrees = FMath::Lerp(A.AngleDegrees, B.AngleDegrees, Alpha);
		Result.Center = FMath::Lerp(A.Center, B.Center, Alpha);
		Result.Radius = FMath::Lerp(A.Radius, B.Radius, Alpha);
		for (int32 Index = 0; Index < Result.Stops.Num(); ++Index)
		{
			Result.Stops[Index].Position = FMath::Lerp(A.Stops[Index].Position, B.Stops[Index].Position, Alpha);
			Result.Stops[Index].Color = LerpColor(A.Stops[Index].Color, B.Stops[Index].Color, Alpha);
		}
		return Result;
	}

	if (A.Type == EPrismFillType::Image && B.Type == EPrismFillType::Image && IsSameBrush(A.Brush, B.Brush))
	{
		FPrismPaint Result = A;
		Result.Color = LerpColor(A.Color, B.Color, Alpha);
		Result.Slice = LerpMargin(A.Slice, B.Slice, Alpha);
		return Result;
	}

	// A solid colour against a gradient: treat the solid as a gradient of that one colour, so the blend stays smooth.
	const bool bAIsGradient = A.Type != EPrismFillType::Solid && A.Type != EPrismFillType::Image;
	const bool bBIsGradient = B.Type != EPrismFillType::Solid && B.Type != EPrismFillType::Image;
	if (A.Type == EPrismFillType::Solid && bBIsGradient)
	{
		FPrismPaint Result = B;
		for (FPrismPaintStop& Stop : Result.Stops)
		{
			Stop.Color = LerpColor(A.Color, Stop.Color, Alpha);
		}
		return Result;
	}
	if (bAIsGradient && B.Type == EPrismFillType::Solid)
	{
		FPrismPaint Result = A;
		for (FPrismPaintStop& Stop : Result.Stops)
		{
			Stop.Color = LerpColor(Stop.Color, B.Color, Alpha);
		}
		return Result;
	}

	// Different kinds that cannot be blended in one paint (an image against a gradient, two different images).
	return Alpha < 0.5f ? A : B;
}

bool FPrismPaint::operator==(const FPrismPaint& Other) const
{
	return Type == Other.Type
		&& Color == Other.Color
		&& AngleDegrees == Other.AngleDegrees
		&& Center == Other.Center
		&& Radius == Other.Radius
		&& bInterpolateInSRGB == Other.bInterpolateInSRGB
		&& PrismShapeDescPrivate::IsSameBrush(Brush, Other.Brush)
		&& ImageFit == Other.ImageFit
		&& Slice == Other.Slice
		&& Stops == Other.Stops
		&& Padding == Other.Padding
		&& bHasCornerRadii == Other.bHasCornerRadii
		&& (!bHasCornerRadii || CornerRadii == Other.CornerRadii);
}

bool FPrismStrokeLayer::IsVisible() const
{
	if (Widths.Left <= 0.f && Widths.Top <= 0.f && Widths.Right <= 0.f && Widths.Bottom <= 0.f)
	{
		return false;
	}
	if (bPerSideColors)
	{
		return SideColors[0].A > 0.f || SideColors[1].A > 0.f || SideColors[2].A > 0.f || SideColors[3].A > 0.f;
	}
	return Paint.IsVisible();
}

bool FPrismStrokeLayer::IsDashed() const
{
	return Gap > (bRoundCaps ? Widths.Left : 0.f) && Widths == FMargin(Widths.Left);
}

FPrismStrokeLayer FPrismStrokeLayer::Lerp(const FPrismStrokeLayer& A, const FPrismStrokeLayer& B, float Alpha)
{
	using namespace PrismShapeDescPrivate;

	FPrismStrokeLayer Result = Alpha < 0.5f ? A : B;
	Result.Widths = LerpMargin(A.Widths, B.Widths, Alpha);
	if (A.Gap > 0.f || B.Gap > 0.f)
	{
		// A solid stroke is dashes without gaps between them: from there the gaps open where they are.
		const float DashA = A.Gap > 0.f ? A.Dash : B.Dash + B.Gap;
		const float DashB = B.Gap > 0.f ? B.Dash : A.Dash + A.Gap;
		Result.Dash = FMath::Lerp(DashA, DashB, Alpha);
		Result.Gap = FMath::Lerp(A.Gap, B.Gap, Alpha);
		Result.bRoundCaps = A.Gap > 0.f && (B.Gap <= 0.f || Alpha < 0.5f) ? A.bRoundCaps : B.bRoundCaps;
	}
	Result.Paint = FPrismPaint::Lerp(A.Paint, B.Paint, Alpha);
	Result.bPerSideColors = A.bPerSideColors || B.bPerSideColors;
	if (Result.bPerSideColors)
	{
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FLinearColor ColorA = A.bPerSideColors ? A.SideColors[Side] : A.Paint.Color;
			const FLinearColor ColorB = B.bPerSideColors ? B.SideColors[Side] : B.Paint.Color;
			Result.SideColors[Side] = LerpColor(ColorA, ColorB, Alpha);
		}
	}
	return Result;
}

FPrismStrokeLayer FPrismStrokeLayer::AsTransparent() const
{
	FPrismStrokeLayer Result = *this;
	Result.Paint = Paint.WithOpacity(0.f);
	for (FLinearColor& SideColor : Result.SideColors)
	{
		SideColor.A = 0.f;
	}
	return Result;
}

bool FPrismStrokeLayer::operator==(const FPrismStrokeLayer& Other) const
{
	if (Dash != Other.Dash || Gap != Other.Gap || bRoundCaps != Other.bRoundCaps)
	{
		return false;
	}
	if (Alignment != Other.Alignment || Widths != Other.Widths || bPerSideColors != Other.bPerSideColors || Paint != Other.Paint)
	{
		return false;
	}
	if (bPerSideColors)
	{
		for (int32 Side = 0; Side < 4; ++Side)
		{
			if (SideColors[Side] != Other.SideColors[Side])
			{
				return false;
			}
		}
	}
	return true;
}

FPrismShadowLayer FPrismShadowLayer::Lerp(const FPrismShadowLayer& A, const FPrismShadowLayer& B, float Alpha)
{
	FPrismShadowLayer Result;
	Result.bInner = Alpha < 0.5f ? A.bInner : B.bInner;
	Result.Offset = FMath::Lerp(A.Offset, B.Offset, Alpha);
	Result.Blur = FMath::Lerp(A.Blur, B.Blur, Alpha);
	Result.Spread = FMath::Lerp(A.Spread, B.Spread, Alpha);
	Result.Color = PrismShapeDescPrivate::LerpColor(A.Color, B.Color, Alpha);
	return Result;
}

FPrismShadowLayer FPrismShadowLayer::AsTransparent() const
{
	FPrismShadowLayer Result = *this;
	Result.Color.A = 0.f;
	return Result;
}

bool FPrismShadowLayer::operator==(const FPrismShadowLayer& Other) const
{
	return bInner == Other.bInner && Offset == Other.Offset && Blur == Other.Blur && Spread == Other.Spread && Color == Other.Color;
}

bool FPrismShapeDesc::HasAnythingToDraw() const
{
	if (Opacity <= 0.f)
	{
		return false;
	}
	if (BackgroundBlur > 0.f)
	{
		return true;
	}
	for (const FPrismPaint& Fill : Fills)
	{
		if (Fill.IsVisible())
		{
			return true;
		}
	}
	for (const FPrismStrokeLayer& Stroke : Strokes)
	{
		if (Stroke.IsVisible())
		{
			return true;
		}
	}
	for (const FPrismShadowLayer& Shadow : Shadows)
	{
		if (Shadow.IsVisible())
		{
			return true;
		}
	}
	return false;
}

bool FPrismShapeDesc::HasOpaqueFill() const
{
	if (Opacity < 1.f)
	{
		return false;
	}
	for (const FPrismPaint& Fill : Fills)
	{
		// A layer of its own size may leave part of the shape uncovered.
		if (Fill.IsOpaque() && !Fill.HasOwnGeometry())
		{
			return true;
		}
	}
	return false;
}

FMargin FPrismShapeDesc::ComputeOverflow() const
{
	FMargin Overflow(0.f);
	for (const FPrismPaint& Fill : Fills)
	{
		if (Fill.IsVisible())
		{
			Overflow.Left = FMath::Max(Overflow.Left, -Fill.Padding.Left);
			Overflow.Top = FMath::Max(Overflow.Top, -Fill.Padding.Top);
			Overflow.Right = FMath::Max(Overflow.Right, -Fill.Padding.Right);
			Overflow.Bottom = FMath::Max(Overflow.Bottom, -Fill.Padding.Bottom);
		}
	}
	for (const FPrismStrokeLayer& Stroke : Strokes)
	{
		if (!Stroke.IsVisible() || Stroke.Alignment == EPrismStrokeAlignment::Inside)
		{
			continue;
		}
		const float Factor = Stroke.Alignment == EPrismStrokeAlignment::Outside ? 1.f : 0.5f;
		Overflow.Left = FMath::Max(Overflow.Left, Stroke.Widths.Left * Factor);
		Overflow.Top = FMath::Max(Overflow.Top, Stroke.Widths.Top * Factor);
		Overflow.Right = FMath::Max(Overflow.Right, Stroke.Widths.Right * Factor);
		Overflow.Bottom = FMath::Max(Overflow.Bottom, Stroke.Widths.Bottom * Factor);
	}
	for (const FPrismShadowLayer& Shadow : Shadows)
	{
		if (Shadow.bInner || !Shadow.IsVisible())
		{
			continue;
		}
		const float Reach = FMath::Max(Shadow.Spread, 0.f) + FMath::Max(Shadow.Blur, 0.f) * 1.25f;
		Overflow.Left = FMath::Max(Overflow.Left, Reach - Shadow.Offset.X);
		Overflow.Top = FMath::Max(Overflow.Top, Reach - Shadow.Offset.Y);
		Overflow.Right = FMath::Max(Overflow.Right, Reach + Shadow.Offset.X);
		Overflow.Bottom = FMath::Max(Overflow.Bottom, Reach + Shadow.Offset.Y);
	}
	return Overflow;
}

void FPrismShapeDesc::Lerp(const FPrismShapeDesc& A, const FPrismShapeDesc& B, float Alpha, FPrismShapeDesc& Out)
{
	using namespace PrismShapeDescPrivate;

	if (Alpha <= 0.f)
	{
		Out = A;
		return;
	}
	if (Alpha >= 1.f)
	{
		Out = B;
		return;
	}

	Out.CornerRadii = FMath::Lerp(A.CornerRadii, B.CornerRadii, Alpha);
	Out.bCutCorners = Alpha < 0.5f ? A.bCutCorners : B.bCutCorners;
	Out.CornerSmoothing = FMath::Lerp(A.CornerSmoothing, B.CornerSmoothing, Alpha);
	Out.BackgroundBlur = FMath::Lerp(A.BackgroundBlur, B.BackgroundBlur, Alpha);
	Out.Opacity = FMath::Lerp(A.Opacity, B.Opacity, Alpha);
	Out.bShadowsBehindTransparentFill = Alpha < 0.5f ? A.bShadowsBehindTransparentFill : B.bShadowsBehindTransparentFill;

	// Fills have no transparent twin helper of their own: a missing fill is the other side's fill at zero opacity.
	const int32 NumFills = FMath::Max(A.Fills.Num(), B.Fills.Num());
	Out.Fills.Reset(NumFills);
	for (int32 Index = 0; Index < NumFills; ++Index)
	{
		if (A.Fills.IsValidIndex(Index) && B.Fills.IsValidIndex(Index))
		{
			Out.Fills.Add(FPrismPaint::Lerp(A.Fills[Index], B.Fills[Index], Alpha));
		}
		else if (A.Fills.IsValidIndex(Index))
		{
			Out.Fills.Add(A.Fills[Index].WithOpacity(1.f - Alpha));
		}
		else
		{
			Out.Fills.Add(B.Fills[Index].WithOpacity(Alpha));
		}
	}

	LerpLayers<FPrismStrokeLayer>(A.Strokes, B.Strokes, Alpha, Out.Strokes);
	LerpLayers<FPrismShadowLayer>(A.Shadows, B.Shadows, Alpha, Out.Shadows);
}

bool FPrismShapeDesc::operator==(const FPrismShapeDesc& Other) const
{
	return CornerRadii == Other.CornerRadii
		&& bCutCorners == Other.bCutCorners
		&& CornerSmoothing == Other.CornerSmoothing
		&& BackgroundBlur == Other.BackgroundBlur
		&& Opacity == Other.Opacity
		&& bShadowsBehindTransparentFill == Other.bShadowsBehindTransparentFill
		&& Fills == Other.Fills
		&& Strokes == Other.Strokes
		&& Shadows == Other.Shadows;
}
