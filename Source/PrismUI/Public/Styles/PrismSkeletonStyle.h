#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismSkeletonStyle.generated.h"

/** The design of a skeleton block: its colours, corners and motion. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSkeletonLook
{
	GENERATED_BODY()

	FPrismSkeletonLook();

	/** The block's colour at rest. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton")
	FPrismColor Color;

	/** The colour of the shimmer's light at its brightest, or of the pulse at its peak. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton")
	FPrismColor HighlightColor;

	/** Corners of a Rounded block. A Circle block ignores it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skeleton")
	FPrismCornerRadius CornerRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	EPrismSkeletonMotion Motion = EPrismSkeletonMotion::Shimmer;

	/** Seconds for one sweep of the shimmer across the screen, or one pulse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.2", EditCondition = "Motion != EPrismSkeletonMotion::None", EditConditionHides))
	float CycleTime = 1.4f;

	/** Width of the shimmer's light, in Slate units. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "8", EditCondition = "Motion == EPrismSkeletonMotion::Shimmer", EditConditionHides))
	float ShimmerWidth = 240.f;
};

UCLASS(BlueprintType)
class PRISMUI_API UPrismSkeletonStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismSkeletonLook Look;
};
