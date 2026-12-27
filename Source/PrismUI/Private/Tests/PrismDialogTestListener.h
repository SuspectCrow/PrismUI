#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PrismDialogTestListener.generated.h"

/** For the automation tests only: records what a Prism Dialog's On Result and the dialog nodes' pins (dynamic delegates) send. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismDialogTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleResult(FName ButtonId) { Results.Add(ButtonId); }

	/** For the Show Prism Confirm node's Yes and No pins, which carry no value. */
	UFUNCTION()
	void HandleYes() { Results.Add(TEXT("Yes")); }

	UFUNCTION()
	void HandleNo() { Results.Add(TEXT("No")); }

	TArray<FName> Results;
};
