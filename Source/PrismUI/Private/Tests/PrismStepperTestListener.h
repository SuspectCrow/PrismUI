#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PrismStepperTestListener.generated.h"

/** For the automation tests only: records what a Prism Stepper reports. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismStepperTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleSelectionChanged(int32 SelectedIndex, UObject* SelectedItem)
	{
		Indices.Add(SelectedIndex);
		LastItem = SelectedItem;
	}

	/** Every reported index since the last call. */
	TArray<int32> Take()
	{
		TArray<int32> Taken = MoveTemp(Indices);
		Indices.Reset();
		return Taken;
	}

	TArray<int32> Indices;

	UPROPERTY()
	TObjectPtr<UObject> LastItem;
};
