#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "PrismAssetFactory.generated.h"

/**
 * Makes one kind of Prism asset from the Content Browser's Add menu and from the list of an asset property. A child only
 * names its class: the menu's section comes from the class's asset definition.
 */
UCLASS(Abstract)
class PRISMUIEDITOR_API UPrismAssetFactory : public UFactory
{
	GENERATED_BODY()

public:
	UPrismAssetFactory();

	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn) override;
	virtual FString GetDefaultNewAssetName() const override;
	virtual FText GetDisplayName() const override;

protected:
	/** The prefix and the class's name without Prism. */
	FString MakeAssetName(const UClass& Class) const;

	/** Before a new asset's name. */
	FString NamePrefix = TEXT("UI_");
};
