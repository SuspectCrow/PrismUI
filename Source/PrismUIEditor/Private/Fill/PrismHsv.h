#pragma once

#include "CoreMinimal.h"

/**
 * A colour as the colour area picks it: hue, saturation and value of the sRGB colour, as Figma has them. It remembers the
 * hue of a grey and the saturation of black, so that a drag through them comes back to the same colour.
 */
struct FPrismHsv
{
	/** 0 to 1, once round. */
	float Hue = 0.f;
	float Saturation = 0.f;
	float Value = 0.f;

	/** Linear and opaque. */
	FLinearColor ToColor() const;
	/** Takes a linear colour over, unless it is the one this already is. Brighter than white counts as white. */
	void Follow(const FLinearColor& Color);

	/** The linear value of an sRGB one, 0 to 1. */
	static float ToLinear(float Srgb);
	static float ToSrgb(float Linear);
};
