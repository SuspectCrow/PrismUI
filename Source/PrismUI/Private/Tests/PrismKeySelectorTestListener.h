#pragma once

#include "CoreMinimal.h"
#include "Framework/Commands/InputChord.h"
#include "UObject/Object.h"
#include "PrismKeySelectorTestListener.generated.h"

/** For the automation tests only: records what a Prism Key Selector reports. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismKeySelectorTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleSelected(FInputChord SelectedKey)
	{
		++SelectedCount;
		LastChord = SelectedKey;
	}

	UFUNCTION()
	void HandleCancelled()
	{
		++CancelledCount;
	}

	UFUNCTION()
	void HandleListeningChanged(bool bIsListening)
	{
		ListeningChanges.Add(bIsListening);
	}

	int32 SelectedCount = 0;
	int32 CancelledCount = 0;
	FInputChord LastChord;
	TArray<bool> ListeningChanges;
};
