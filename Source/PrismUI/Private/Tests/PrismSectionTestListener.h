#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PrismSectionTestListener.generated.h"

/** For the automation tests only: records what a Prism Section reports. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismSectionTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleExpandedChanged(bool bExpanded) { Reports.Add(bExpanded); }

	/** Everything reported since the last call. */
	TArray<bool> Take()
	{
		TArray<bool> Taken = MoveTemp(Reports);
		Reports.Reset();
		return Taken;
	}

	TArray<bool> Reports;
};
