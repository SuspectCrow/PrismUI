#pragma once

#include "CoreMinimal.h"

class UInputAction;
class UWidget;
struct FKey;

namespace PrismActionKeys
{
	/** Whether the key is one that the widget's player has for an Input Action now, by their mapping contexts. */
	bool IsMapped(const UInputAction& Action, const UWidget* Widget, const FKey& Key);
}
