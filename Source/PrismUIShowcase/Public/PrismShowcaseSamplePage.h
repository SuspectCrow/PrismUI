#pragma once

#include "CoreMinimal.h"
#include "PrismShowcaseItem.h"
#include "PrismShowcasePage.h"
#include "PrismShowcaseSamplePage.generated.h"

class UPrismIcon;
class UPrismProgressBar;
class UPrismRichText;
class UPrismTileView;

/** The showcase's sample screen: a bag whose items can be looked at, equipped and dropped. */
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

	/** Shows the chosen item beside the bag, and its tile as it is now. */
	void RefreshItem();

	/** The item looked at. Kept here, because the bag forgets it when the page is closed. */
	UPROPERTY(Transient)
	TObjectPtr<UPrismShowcaseItem> ChosenItem;

	UPROPERTY(Transient)
	TObjectPtr<UPrismShowcaseItem> EquippedItem;
};
