#include "Fill/PrismHsv.h"

namespace PrismHsvPrivate
{
	constexpr float Degrees = 360.f;
	/** Half a step of an 8 bit channel. */
	constexpr float SameColor = 0.5f / 255.f;

	FLinearColor ToSrgb(const FLinearColor& Color)
	{
		return FLinearColor(FPrismHsv::ToSrgb(Color.R), FPrismHsv::ToSrgb(Color.G), FPrismHsv::ToSrgb(Color.B));
	}
}

float FPrismHsv::ToLinear(float Srgb)
{
	const float Clamped = FMath::Clamp(Srgb, 0.f, 1.f);
	return Clamped <= 0.04045f ? Clamped / 12.92f : FMath::Pow((Clamped + 0.055f) / 1.055f, 2.4f);
}

float FPrismHsv::ToSrgb(float Linear)
{
	const float Clamped = FMath::Clamp(Linear, 0.f, 1.f);
	return Clamped <= 0.0031308f ? Clamped * 12.92f : 1.055f * FMath::Pow(Clamped, 1.f / 2.4f) - 0.055f;
}

FLinearColor FPrismHsv::ToColor() const
{
	const FLinearColor Srgb = FLinearColor(FMath::Frac(Hue) * PrismHsvPrivate::Degrees, Saturation, Value).HSVToLinearRGB();
	return FLinearColor(ToLinear(Srgb.R), ToLinear(Srgb.G), ToLinear(Srgb.B));
}

void FPrismHsv::Follow(const FLinearColor& Color)
{
	using namespace PrismHsvPrivate;
	const FLinearColor Srgb = ::PrismHsvPrivate::ToSrgb(Color);
	const FLinearColor Mine = ::PrismHsvPrivate::ToSrgb(ToColor());
	if (FMath::Abs(Srgb.R - Mine.R) < SameColor && FMath::Abs(Srgb.G - Mine.G) < SameColor && FMath::Abs(Srgb.B - Mine.B) < SameColor)
	{
		return;
	}
	const FLinearColor Hsv = Srgb.LinearRGBToHSV();
	Value = Hsv.B;
	if (Value > SameColor)
	{
		Saturation = Hsv.G;
		if (Saturation > SameColor)
		{
			Hue = Hsv.R / Degrees;
		}
	}
}
