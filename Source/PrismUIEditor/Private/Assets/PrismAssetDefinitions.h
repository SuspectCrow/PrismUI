#pragma once

#include "CoreMinimal.h"
#include "AssetDefinition_DataAsset.h"
#include "PrismAssetDefinitions.generated.h"

/** How the Content Browser lists and opens a Prism asset: under Prism UI, in Prism's window. The rest is a data asset's. */
UCLASS(Abstract)
class UPrismAssetDefinition : public UAssetDefinition_DataAsset
{
	GENERATED_BODY()

public:
	virtual FLinearColor GetAssetColor() const override;
	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override;
	virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};

UCLASS()
class UPrismStyleAssetDefinition : public UPrismAssetDefinition
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override;
	/** The kind of style. */
	virtual FText GetAssetDisplayName(const FAssetData& AssetData) const override;
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
	virtual TConstArrayView<FAssetCategoryPath> GetAssetCategories() const override;
};

UCLASS()
class UPrismKeyGlyphsAssetDefinition : public UPrismAssetDefinition
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override;
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
};

/** A theme opens in the Token Editor. */
UCLASS()
class UPrismThemeAssetDefinition : public UPrismAssetDefinition
{
	GENERATED_BODY()

public:
	virtual FText GetAssetDisplayName() const override;
	virtual TSoftClassPtr<UObject> GetAssetClass() const override;
	virtual EAssetCommandResult OpenAssets(const FAssetOpenArgs& OpenArgs) const override;
};
