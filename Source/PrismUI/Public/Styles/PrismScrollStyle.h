#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismScrollStyle.generated.h"

/** The design of a scroll bar: a track, a thumb with looks per state, and how thick they are. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismScrollLook
{
	GENERATED_BODY()

	FPrismScrollLook();

	/** The groove the thumb moves in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar")
	FPrismShapeAppearance Track;

	/** The thumb. Hovered (the pointer is over the bar), Pressed (while dragged) and Disabled are the states it shows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar")
	FPrismInteractiveLook Thumb;

	/** Thickness of the track and the thumb. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar")
	FPrismScalar Thickness = FPrismScalar(6.f);

	/**
	 * Thickness while the pointer is over the bar or the thumb is dragged. 0 keeps Thickness. The bar always takes the
	 * larger of the two, so growing never moves the content.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar")
	FPrismScalar HoverThickness = FPrismScalar(10.f);

	/** Space between the bar's edges and its track. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar")
	FMargin Padding = FMargin(2.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar")
	FPrismSideTokens PaddingTokens;

	/** Auto Hide: seconds after the last scroll, or after the pointer leaves the bar, before it fades out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scroll Bar", meta = (ClampMin = "0"))
	float AutoHideDelay = 1.f;

	/** How the bar grows under the pointer and fades in and out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	FPrismTransition Transition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));

	/**
	 * What shows that there is more beyond an edge. Fade suits a ground that is not one colour. It costs more to draw than a
	 * shadow: two small copies of the screen per edge that fades.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edges")
	EPrismScrollEdgeEffect EdgeEffect = EPrismScrollEdgeEffect::Shadow;

	/**
	 * A strip over the content at an edge that has more beyond it. Design it for the top edge: a gradient at 180
	 * (pointing down, into the content) that fades out. The other edges turn it, gradients and corner radii, to face
	 * their way.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edges", meta = (EditCondition = "EdgeEffect == EPrismScrollEdgeEffect::Shadow", EditConditionHides))
	FPrismShapeAppearance EdgeShadow;

	/** How far the shadow or the fade reaches into the content. It also comes in over this distance as the edge scrolls away. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Edges", meta = (DisplayName = "Edge Size"))
	FPrismScalar EdgeShadowSize = FPrismScalar(24.f);
};

UCLASS(BlueprintType)
class PRISMUI_API UPrismScrollStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismScrollLook Look;
};
