#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Widgets/PrismMenuComponent.h"
#include "PrismMenuScreenTestListener.generated.h"

/** For the automation tests only: gives a Prism Menu component its rows, and records what it and the Show Prism Menu node send. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismMenuScreenTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleOpening(UPrismMenuComponent* Component)
	{
		TArray<UPrismMenuItem*> Items;
		if (!bNothingToOffer)
		{
			Items.Add(UPrismMenuItem::MakePrismMenuItem(TEXT("Equip"), INVTEXT("Equip"), NAME_None));
			Items.Add(UPrismMenuItem::MakePrismSubmenu(INVTEXT("Send"), NAME_None, { UPrismMenuItem::MakePrismMenuItem(TEXT("SendChest"), INVTEXT("Chest"), NAME_None) }));
		}
		Component->SetItems(Items);
	}

	UFUNCTION()
	void HandleChosen(FName ItemId, UPrismMenuItem* Item) { Events.Add(ItemId.ToString()); }

	UFUNCTION()
	void HandleCancelled(FName ItemId, UPrismMenuItem* Item) { Events.Add(TEXT("cancelled")); }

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
	bool bNothingToOffer = false;
};
