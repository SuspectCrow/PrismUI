#pragma once

#include "CoreMinimal.h"
#include "EditorValidatorBase.h"
#include "PrismTokenValidator.generated.h"

/**
 * Reports wrong tokens in Prism themes, Prism style assets and Widget Blueprints (see PrismTokenCheck) wherever the editor
 * validates data: when an asset is saved, with Validate Assets in the Content Browser, and in the DataValidation commandlet.
 */
UCLASS()
class UPrismTokenValidator : public UEditorValidatorBase
{
	GENERATED_BODY()

protected:
	virtual bool CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const override;
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;
};
