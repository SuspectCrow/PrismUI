#pragma once

#include "CoreMinimal.h"
#include "PrismShowcaseItem.h"
#include "PrismShowcasePage.h"
#include "PrismShowcaseListsPage.generated.h"

class UCommonActivatableWidget;
class UPrismListView;
class UPrismReveal;
class UPrismScreenStack;
class UPrismShowcaseScreen;
class UPrismTileView;

/** The showcase's page of lists and navigation: fills the lists, opens the reveal and pushes screens on the stack. */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Lists Page"))
class PRISMUISHOWCASE_API UPrismShowcaseListsPage : public UPrismShowcasePage
{
	GENERATED_BODY()

public:
	/** What the list and the tiles show. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase", meta = (TitleProperty = "Name"))
	TArray<FPrismShowcaseItemData> Items;

	/** The screens the stack shows. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TSubclassOf<UPrismShowcaseScreen> ScreenClass;

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismListView> ItemList;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismTileView> ItemTiles;

	/** Opens and closes Details. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismButton> DetailsButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismReveal> Details;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidget))
	TObjectPtr<UPrismScreenStack> Screens;

private:
	void HandleDetailsClicked();
	void OpenScreen();
	void HandleScreenShown(UCommonActivatableWidget* Screen);

	/** The screen shown before, by its number. */
	int32 LastScreen = 0;
};
