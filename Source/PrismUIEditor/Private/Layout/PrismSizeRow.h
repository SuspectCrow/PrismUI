#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class FPrismSizeLimits;
enum class EPrismSizeLimit : uint8;

/** The controls of a size in the Details panel: width and height, and the limits only where they are set. */
namespace PrismSizeRow
{
	/** [W] [H] [lock]. The arrow in a box fixes the side, lets it go, and adds or removes its min and max. */
	TSharedRef<SWidget> MakeHeader(const TSharedRef<FPrismSizeLimits>& Limits);

	/** [W] [H] [bin] for the min or the max pair. */
	TSharedRef<SWidget> MakePair(const TSharedRef<FPrismSizeLimits>& Limits, EPrismSizeLimit Width, EPrismSizeLimit Height);

	TSharedRef<SWidget> MakeRatio(const TSharedRef<FPrismSizeLimits>& Limits);
}
