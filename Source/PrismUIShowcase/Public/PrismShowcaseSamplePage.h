#pragma once

#include "CoreMinimal.h"
#include "Core/PrismNotification.h"
#include "PrismShowcaseItem.h"
#include "PrismShowcasePage.h"
#include "PrismShowcaseSamplePage.generated.h"

class UPrismIcon;
class UPrismMenuComponent;
class UPrismMenuItem;
class UPrismProgressBar;
class UPrismRichText;
class UPrismTileView;

/** The showcase's sample screen: a bag whose items can be looked at, equipped and dropped, and have a menu. */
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

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTileView> Bag;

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

	/** An empty place in the bag, or null. */
	UPrismShowcaseItem* FindEmptyPlace() const;

	/** Takes that many of the chosen item out of the bag. */
	void TakeOut(int32 Count);

	void Notify(const FText& Title, const FText& Body, EPrismNotificationKind Kind, FName Icon);

	/** Shows the chosen item beside the bag, and its tile as it is now. */
	void RefreshItem();
	void RefreshTile(UPrismShowcaseItem* Item);

	/** The item looked at. Kept here, because the bag forgets it when the page is closed. */
	UPROPERTY(Transient)
	TObjectPtr<UPrismShowcaseItem> ChosenItem;

	UPROPERTY(Transient)
	TObjectPtr<UPrismShowcaseItem> EquippedItem;
};
