#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismProgressBarStyle.generated.h"

/**
 * The design of a progress bar. Track, fill and buffer are three separate shapes, each with its own fills, radii,
 * strokes and shadows; thickness and padding are plain numbers.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismProgressBarLook
{
	GENERATED_BODY()

	FPrismProgressBarLook();

	/** The background the fill moves in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar")
	FPrismShapeAppearance Track;

	/** The part that shows the value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar")
	FPrismShapeAppearance Fill;

	/** A second, usually fainter fill behind the main one: loaded-but-not-played, or pending damage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar")
	FPrismShapeAppearance Buffer;

	/** Size across the bar, or across the ring's line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar")
	FPrismScalar Thickness = FPrismScalar(8.f);

	/** Space between the track's edge and the fill, on each side. On a ring Top is its outside and Bottom its inside. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar")
	FMargin FillPadding = FMargin(0.f);

	/** A theme number token for each side of Fill Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar")
	FPrismSideTokens FillPaddingTokens;

	/** Space between the pieces of a segmented bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Progress Bar", meta = (ClampMin = "0"))
	float SegmentGap = 4.f;

	/** How the fill moves to a new value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	FPrismTransition ValueTransition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));

	/** Indeterminate mode: the moving piece's share of the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.05", ClampMax = "1", UIMin = "0.05", UIMax = "1"))
	float MarqueeFraction = 0.3f;

	/** Indeterminate mode: seconds for one trip from end to end, or for one turn of a ring. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.05"))
	float MarqueeDuration = 1.2f;
};

UCLASS(BlueprintType)
class PRISMUI_API UPrismProgressBarStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismProgressBarLook Look;
};
