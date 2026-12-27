#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class FPrismFillEdit;

/** The choice at the top of the fill window: solid, gradient, image or material. */
namespace PrismFillTabs
{
	TSharedRef<SWidget> Make(const TSharedRef<FPrismFillEdit>& Fill);
}
