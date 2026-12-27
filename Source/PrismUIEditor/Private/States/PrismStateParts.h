#pragma once

#include "CoreMinimal.h"
#include "Styles/PrismLook.h"

class IPropertyHandle;

/** What a state can change, each with a switch of its own in FPrismLookOverride. */
enum class EPrismLookPart : uint8
{
	Fills,
	CornerRadius,
	Strokes,
	Shadows,
	ContentColor,
	Opacity,
	Scale,
	Translation,
	Rotation
};

namespace PrismStateParts
{
	/** True when any selected object's state changes the part. */
	bool IsOn(const IPropertyHandle& State, EPrismLookPart Part);

	/** The part starts as it is in Normal, unless the state has one from before: turning it on alone changes nothing on screen. */
	void TurnOn(const TSharedRef<IPropertyHandle>& State, EPrismLookPart Part);
	void TurnOff(const TSharedRef<IPropertyHandle>& State, EPrismLookPart Part);

	/** True when the state looks different from the one below it in any way. */
	bool ChangesAnything(const FPrismLookOverride& State);
}
