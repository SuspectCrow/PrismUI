#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "UObject/Object.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismItemDrag.h"
#include "Widgets/PrismTileView.h"
#include "PrismTileDragTestTypes.generated.h"

/** For the automation tests only: a place in a bag. Name is what lies there, None for an empty place. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTileDragTestItem : public UObject
{
	GENERATED_BODY()

public:
	FName Name;
};

/** For the automation tests only: a tile that asks its list for its item, as many games' tiles do. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTileDragTestEntry : public UPrismButton, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	FName Shown;

protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override
	{
		IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
		const UPrismTileDragTestItem* Item = GetListItem<UPrismTileDragTestItem>();
		Shown = Item ? Item->Name : NAME_None;
	}
};

/** For the automation tests only: the game behind a bag and a chest. It swaps what is dropped and keeps the key in the bag. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTileDragTestGame : public UObject
{
	GENERATED_BODY()

public:
	void Listen(UPrismTileView& View)
	{
		View.OnCanPickUp.AddDynamic(this, &UPrismTileDragTestGame::HandleCanPickUp);
		View.OnCanDrop.AddDynamic(this, &UPrismTileDragTestGame::HandleCanDrop);
		View.OnItemDropped.AddDynamic(this, &UPrismTileDragTestGame::HandleDropped);
		View.OnDragStateChanged.AddDynamic(this, &UPrismTileDragTestGame::HandleState);
	}

	/** Everything heard since the last call: "up Sword, drag, ask chest 4, drop Sword bag 0 > chest 4, end". */
	FString Take()
	{
		const FString Taken = FString::Join(Events, TEXT(", "));
		Events.Reset();
		return Taken;
	}

	static FString Describe(const UPrismTileView* View, const UObject* Item)
	{
		return View ? FString::Printf(TEXT("%s %d"), *View->GetName(), View->GetIndexForItem(Item)) : TEXT("nowhere");
	}

	UFUNCTION()
	void HandleCanPickUp(UPrismItemDrag* Drag)
	{
		const UPrismTileDragTestItem* Item = CastChecked<UPrismTileDragTestItem>(Drag->GetItem());
		Events.Add(TEXT("up ") + Item->Name.ToString());
		if (Item->Name.IsNone())
		{
			Drag->Refuse(FText::GetEmpty());
		}
	}

	UFUNCTION()
	void HandleCanDrop(UPrismItemDrag* Drag)
	{
		Events.Add(TEXT("ask ") + Describe(Drag->GetTargetView(), Drag->GetTargetItem()));
		if (CastChecked<UPrismTileDragTestItem>(Drag->GetItem())->Name == TEXT("Key") && Drag->GetTargetView() != Drag->GetSourceView())
		{
			Drag->Refuse(INVTEXT("The key stays in the bag."));
		}
	}

	UFUNCTION()
	void HandleDropped(UPrismItemDrag* Drag)
	{
		UPrismTileDragTestItem* From = CastChecked<UPrismTileDragTestItem>(Drag->GetItem());
		UPrismTileDragTestItem* To = CastChecked<UPrismTileDragTestItem>(Drag->GetTargetItem());
		Events.Add(FString::Printf(TEXT("drop %s %s > %s"), *From->Name.ToString(), *Describe(Drag->GetSourceView(), From), *Describe(Drag->GetTargetView(), To)));
		Swap(From->Name, To->Name);
	}

	UFUNCTION()
	void HandleState(bool bDragging)
	{
		Events.Add(bDragging ? TEXT("drag") : TEXT("end"));
	}

	TArray<FString> Events;
};
