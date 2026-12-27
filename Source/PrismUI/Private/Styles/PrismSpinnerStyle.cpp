#include "Styles/PrismSpinnerStyle.h"

namespace PrismSpinnerStylePrivate
{
	/** The track is a hint of the path, not a second ring that competes with the arc. */
	constexpr float TrackOpacity = 0.2f;
}

FPrismSpinnerLook::FPrismSpinnerLook()
	: Color(FName(TEXT("Primary")))
	, TrackColor(FName(TEXT("Primary")), PrismSpinnerStylePrivate::TrackOpacity)
{
}
