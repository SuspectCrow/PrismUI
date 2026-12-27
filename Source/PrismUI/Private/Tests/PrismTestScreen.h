#pragma once

#include "CommonActivatableWidget.h"
#include "CoreMinimal.h"
#include "PrismTestScreen.generated.h"

/** For the automation tests only: an empty screen, as CommonUI's own class is abstract. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTestScreen : public UCommonActivatableWidget
{
	GENERATED_BODY()
};
