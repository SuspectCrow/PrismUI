#pragma once

#include "CoreMinimal.h"
#include "Core/PrismNotification.h"
#include "PrismShowcaseItem.h"
#include "PrismShowcasePage.h"
#include "PrismShowcaseSamplePage.generated.h"

class UPrismIcon;
class UPrismItemDrag;
class UPrismMenuComponent;
class UPrismMenuItem;
class UPrismProgressBar;
class UPrismRichText;
class UPrismTileView;

/**
 * The showcase's sample screen: a bag, a chest and a weapon slot. Their items can be looked at, carried from one to the
 * other, equipped and dropped, and those of the bag have a menu.
 */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Sample Page"))
class PRISMUISHOWCASE_API UPrismShowcaseSamplePage : public UPrismShowcasePage
{
	GENERATED_BODY()

public:
	/** What is in the bag to begin with. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (TitleProperty = "Name"))
	TArray<FPrismShowcaseItemData> Items;

	/** Places in the bag. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (ClampMin = "1"))
	int32 Places = 20;

	/** What is in the chest to begin with. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (TitleProperty = "Name"))
	TArray<FPrismShowcaseItemData> ChestItems;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (ClampMin = "1"))
	int32 ChestPlaces = 4;

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTileView> Bag;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTileView> Chest;

	/** A Tile View with one place: what lies there is equipped. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTileView> WeaponSlot;

	/** What is known of the chosen item. Hidden while an empty place is chosen. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UWidget> ItemPanel;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismIcon> ItemIcon;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismText> ItemName;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismRichText> ItemDescription;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismProgressBar> DamageBar;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismText> DamageText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismProgressBar> SpeedBar;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismText> SpeedText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismButton> EquipButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismButton> DropButton;

private:
	void HandleItemChosen(UObject* Item);
	void HandleEquip();
	void HandleDrop();

	/** The Prism Menu component of the bag. */
	UPrismMenuComponent* GetBagMenu() const;

	/** Gives the menu what can be done with the item it is for. */
	UFUNCTION()
	void HandleMenuOpening(UPrismMenuComponent* Component);

	UFUNCTION()
	void HandleMenuItem(FName ItemId, UPrismMenuItem* Item);

	/** An empty place is not picked up. */
	UFUNCTION()
	void HandleCanPickUp(UPrismItemDrag* Drag);

	UFUNCTION()
	void HandleCanDrop(UPrismItemDrag* Drag);

	UFUNCTION()
	void HandleItemDropped(UPrismItemDrag* Drag);

	TArray<UPrismTileView*, TInlineAllocator<3>> GetViews() const { return { Bag, Chest, WeaponSlot }; }

	/** The view a place is in. */
	UPrismTileView* FindView(const UPrismShowcaseItem* Place) const;

	/** An empty place in a view, or null. */
	static UPrismShowcaseItem* FindEmptyPlace(const UPrismTileView& View);

	/** Why something cannot lie in a view. Empty when it can. */
	FText GetWhyNot(const FPrismShowcaseItemData& Data, const UPrismTileView* View) const;

	/** Moves what lies in one place to another: onto the same thing, into an empty place, or the two change places. */
	void Move(UPrismShowcaseItem& From, UPrismShowcaseItem& To);

	/** Looks at the item of a place, wherever it is. */
	void Choose(UPrismShowcaseItem* Place);

	bool IsEquipped(const UPrismShowcaseItem* Place) const { return Place && FindView(Place) == WeaponSlot; }

	/** Takes that many of the chosen item away. */
	void TakeOut(int32 Count);

	void Notify(const FText& Title, const FText& Body, EPrismNotificationKind Kind, FName Icon);

	/** Shows the chosen item in the panel, and its tile as it is now. */
	void RefreshItem();
	void RefreshTile(UPrismShowcaseItem* Item);

	/** The item looked at. Kept here, because the views forget it when the page is closed. */
	UPROPERTY(Transient)
	TObjectPtr<UPrismShowcaseItem> ChosenItem;
};
