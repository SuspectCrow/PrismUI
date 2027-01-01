#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

namespace PrismFocusable
{
	/** Adds the widgets under the widget that can take focus, in tree order. What is inside one of them is its own. */
	void Collect(const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SWidget>>& OutWidgets);
}
