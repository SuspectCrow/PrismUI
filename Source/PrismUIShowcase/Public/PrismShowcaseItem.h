#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Widgets/PrismButton.h"
#include "PrismShowcaseItem.generated.h"

class UPrismBadge;
class UPrismText;

/** Something in a bag, for the showcase's lists. */
USTRUCT(BlueprintType)
struct PRISMUISHOWCASE_API FPrismShowcaseItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText Name;

	/** An icon of the showcase's themes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName Icon;

	/** In rich text: theme tags work. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (MultiLine = "true"))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1"))
	int32 Count = 1;

	/** Shows a dot until the item is looked at. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bNew = false;

	/** Turned on and off in the sample screen's menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bFavorite = false;

	/** Fits into the sample screen's weapon slot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bWeapon = false;

	/** Cannot be put into the sample screen's chest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bStaysInBag = false;

	/** Out of 50. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0", ClampMax = "50"))
	int32 Damage = 0;

	/** Out of 50. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "0", ClampMax = "50"))
	int32 Speed = 0;
};

/** A place in one of the showcase's lists. Lists hold objects, so the data gets one. */
UCLASS(Transient)
class PRISMUISHOWCASE_API UPrismShowcaseItem : public UObject
{
	GENERATED_BODY()

public:
	/** One for each item, and then empty places up to MinCount. */
	static TArray<UObject*> MakeList(UObject* Outer, const TArray<FPrismShowcaseItemData>& Items, int32 MinCount = 0);

	bool IsEmpty() const { return Data.Icon.IsNone(); }

	FPrismShowcaseItemData Data;
};

/** A row or a tile of the showcase's lists: a Prism Button that shows the item it stands for in the parts it has. */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Item Entry"))
class PRISMUISHOWCASE_API UPrismShowcaseItemEntry : public UPrismButton, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	/** Shows its item as it is now. For when the item changed. */
	void Refresh();

protected:
	//~ IUserObjectListEntry
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;

	/** The label is the item's name. Off for a tile, which has room for the icon only. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	bool bShowName = true;

	/** The icon before the label is the item's. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	bool bShowIcon = false;

	/** How many, in words: x12. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> CountText;

	/** How many, when it is more than one. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismBadge> CountBadge;

	/** Shows while the item is new. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismBadge> NewBadge;
};
