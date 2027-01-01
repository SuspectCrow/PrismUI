#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "CommonActivatableWidget.h"
#include "UObject/Object.h"
#include "Widgets/PrismNativeTree.h"
#include "PrismCarouselTestTypes.generated.h"

/** For the automation tests only: records the pages a Prism Carousel reports. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismCarouselTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandlePageChanged(int32 ActivePage, UWidget* Page)
	{
		Pages.Add(ActivePage);
		LastPage = Page;
	}

	/** Every reported page since the last call. */
	TArray<int32> Take()
	{
		TArray<int32> Taken = MoveTemp(Pages);
		Pages.Reset();
		return Taken;
	}

	TArray<int32> Pages;

	UPROPERTY()
	TObjectPtr<UWidget> LastPage;
};

/** For the automation tests only: a page made for an item, as a designer's card Blueprint would be. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismCarouselTestCard : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TObjectPtr<UObject> Item;

protected:
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override
	{
		IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
		Item = ListItemObject;
	}
};

/** For the automation tests only: a screen a test fills itself. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismCarouselTestScreen : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override
	{
		PrismNativeTree::CreateIfNative(*this);
		return Super::Initialize();
	}
};
