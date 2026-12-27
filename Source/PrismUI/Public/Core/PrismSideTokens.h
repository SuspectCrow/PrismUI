#pragma once

#include "CoreMinimal.h"
#include "Layout/Margin.h"
#include "PrismSideTokens.generated.h"

class UPrismTheme;

/** A theme number token for each side, laid over plain numbers. A side with None keeps its number. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSideTokens
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sides", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Left;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sides", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Top;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sides", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Right;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sides", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Bottom;

	bool operator==(const FPrismSideTokens& Other) const = default;

	/** Values with the sides that have a token replaced. A token the theme does not have leaves its side as it was. */
	FMargin Resolve(const UPrismTheme* Theme, const FMargin& Values) const;
};
