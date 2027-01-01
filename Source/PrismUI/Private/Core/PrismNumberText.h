#pragma once

#include "CoreMinimal.h"

struct FSlateFontInfo;

/** How Prism widgets write a number for the player and read one the player typed. */
namespace PrismNumberText
{
	/** The most digits after the point a widget shows. */
	constexpr int32 MaxDecimals = 6;

	/** A number in the player's culture, always with this many digits after the point. */
	FText Format(double Value, int32 Decimals, bool bGrouping);

	/** The number in its text: "{Value}%". An empty format is the number alone. */
	FText Wrap(const FText& Format, const FText& Number);

	/**
	 * Reads what the player typed. Either decimal separator works, whatever the culture writes: 0,5 and 0.5 are the same.
	 * For a whole number (no bDecimals) the culture's thousands separator, as in a pasted 12.500, is passed over.
	 */
	bool Parse(const FString& Text, bool bDecimals, double& OutValue);

	/** Whether a character belongs in a number: a digit, a sign and, with bDecimals, either decimal separator. */
	bool IsTypedCharValid(TCHAR Character, bool bDecimals);

	/**
	 * Width of the widest of these texts, with every digit as wide as the font's widest one: in most fonts 1 is narrower
	 * than 8, and a value must not move what is beside it. Needs a running Slate application.
	 */
	float MeasureWidest(TConstArrayView<FText> Samples, const FSlateFontInfo& Font);
}
