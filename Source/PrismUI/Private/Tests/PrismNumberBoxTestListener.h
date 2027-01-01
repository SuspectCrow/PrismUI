#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PrismNumberBoxTestListener.generated.h"

/** For the automation tests only: records what a Prism Number Box reports. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismNumberBoxTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleChanged(double Value)
	{
		Events.Add(FString::SanitizeFloat(Value, 0));
	}

	UFUNCTION()
	void HandleCommitted(double Value)
	{
		Events.Add(TEXT("done ") + FString::SanitizeFloat(Value, 0));
	}

	/** Everything reported since the last call: "13, 14, done 14". */
	FString Take()
	{
		const FString Taken = FString::Join(Events, TEXT(", "));
		Events.Reset();
		return Taken;
	}

	TArray<FString> Events;
};
