#pragma once

#include "CoreMinimal.h"

/**
 * The sRGB transfer function, per channel. Gradients blend and colour adjustments work on these encoded values,
 * which is what Figma and CSS do. Both clamp to 0..1: colours brighter than white are not kept.
 */
namespace PrismColorMath
{
	inline float LinearToSRGB(float Linear)
	{
		Linear = FMath::Clamp(Linear, 0.f, 1.f);
		return Linear <= 0.0031308f ? Linear * 12.92f : 1.055f * FMath::Pow(Linear, 1.f / 2.4f) - 0.055f;
	}

	inline float SRGBToLinear(float Encoded)
	{
		Encoded = FMath::Clamp(Encoded, 0.f, 1.f);
		return Encoded <= 0.04045f ? Encoded / 12.92f : FMath::Pow((Encoded + 0.055f) / 1.055f, 2.4f);
	}
}
