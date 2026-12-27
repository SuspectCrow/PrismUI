#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismBadgeStyle.generated.h"

/** The design of a Prism Badge: the pill behind the count, the count's text, and the dot's size. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismBadgeLook
{
	GENERATED_BODY()

	FPrismBadgeLook();

	/** The pill behind the count, and the dot. A stroke in the colour behind the badge cuts it out of what it sits on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Badge")
	FPrismShapeAppearance Background;

	/** Space between the pill's edge and the count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Count")
	FMargin Padding = FMargin(5.f, 0.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Count")
	FPrismSideTokens PaddingTokens;

	/** The pill is at least this wide and tall, so one digit makes a circle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Count")
	FPrismScalar MinSize = FPrismScalar(18.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Count", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Label.Small");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Count")
	FPrismColor TextColor = FPrismColor(FName(TEXT("On.Primary")));

	/** Width and height of the dot (Show As Dot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dot")
	FPrismScalar DotSize = FPrismScalar(8.f);
};

/** A Prism Badge design as an asset, to share between badges. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Badge Style"))
class PRISMUI_API UPrismBadgeStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismBadgeLook Look;
};
