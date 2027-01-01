#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Widgets/PrismMenuItem.h"
#include "PrismMenuTestListener.generated.h"

/** For the automation tests only: records what a Prism Menu sends. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismMenuTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleChosen(FName ItemId, UPrismMenuItem* Item) { Events.Add(ItemId.ToString()); }

	UFUNCTION()
	void HandleClosed() { Events.Add(TEXT("closed")); }

	/** What came since the last call, in order. */
	FString Take()
	{
		const FString Result = FString::Join(Events, TEXT(", "));
		Events.Reset();
		return Result;
	}

	TArray<FString> Events;
};
