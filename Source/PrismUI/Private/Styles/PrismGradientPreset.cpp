#include "Styles/PrismGradientPreset.h"

UPrismGradientPreset::UPrismGradientPreset()
{
	// A new preset shows a gradient at once, as a new text gradient does.
	Stops = FPrismGradient().Stops;
}
