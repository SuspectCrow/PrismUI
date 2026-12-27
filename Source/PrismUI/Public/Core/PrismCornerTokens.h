#pragma once

#include "CoreMinimal.h"
#include "PrismCornerTokens.generated.h"

class UPrismTheme;

/** A theme number token for each corner, laid over plain radii. A corner with None keeps its radius. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismCornerTokens
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corners", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName TopLeft;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corners", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName TopRight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corners", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName BottomRight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corners", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName BottomLeft;

	bool IsEmpty() const { return TopLeft.IsNone() && TopRight.IsNone() && BottomRight.IsNone() && BottomLeft.IsNone(); }

	/** The tokens as they are after a quarter turn clockwise: each corner's moves to the next. */
	FPrismCornerTokens GetTurned() const;

	/** Radii (clockwise from the top left) with the corners that have a token replaced. A token the theme does not have leaves its corner as it was. */
	FVector4f Resolve(const UPrismTheme* Theme, const FVector4f& Radii) const;
};
