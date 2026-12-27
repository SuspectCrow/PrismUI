#include "Validation/PrismTokenValidator.h"

#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Misc/DataValidation.h"
#include "Styles/PrismStyleAsset.h"
#include "Validation/PrismTokenCheck.h"
#include "WidgetBlueprint.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismTokenValidator)

bool UPrismTokenValidator::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InObject, FDataValidationContext& InContext) const
{
	return InObject && (InObject->IsA<UPrismTheme>() || InObject->IsA<UPrismStyleAsset>() || InObject->IsA<UWidgetBlueprint>());
}

EDataValidationResult UPrismTokenValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	TArray<PrismTokenCheck::FIssue> Issues;
	if (const UPrismTheme* Theme = Cast<UPrismTheme>(InAsset))
	{
		PrismTokenCheck::CheckTheme(*Theme, Issues);
	}
	else if (const UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(InAsset))
	{
		PrismTokenCheck::CheckWidgetBlueprint(*Blueprint, Issues);
	}
	else if (const UPrismStyleAsset* Style = Cast<UPrismStyleAsset>(InAsset))
	{
		PrismTokenCheck::CheckStyle(*Style, PrismTokenCheck::GetProjectThemes(), &FPrismThemeRegistry::LoadAllThemes, Issues);
	}

	bool bFailed = false;
	for (const PrismTokenCheck::FIssue& Issue : Issues)
	{
		if (Issue.bError)
		{
			bFailed = true;
			AssetFails(InAsset, Issue.Message);
		}
		else
		{
			AssetWarning(InAsset, Issue.Message);
		}
	}
	if (!bFailed)
	{
		AssetPasses(InAsset);
	}
	return GetValidationResult();
}
