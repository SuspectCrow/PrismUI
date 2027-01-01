#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismCarouselStyle.generated.h"

/** The design of a Prism Carousel: how its pages move, the two arrows and the position dots. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismCarouselLook
{
	GENERATED_BODY()

	FPrismCarouselLook();

	/** How a page moves away and the next one comes. 0 seconds changes them at once, as reduced motion does. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pages")
	FPrismTransition Transition = FPrismTransition(FName(TEXT("Duration.Slow")), 0.3f, FName(TEXT("Easing.Standard")));

	/** Space between two pages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pages")
	FPrismScalar PageSpacing = FPrismScalar(FName(TEXT("Spacing.4")), 16.f);

	/** Opacity of the pages beside the active one, which show when the carousel has a Peek. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pages", meta = (ClampMin = "0", ClampMax = "1"))
	float NeighborOpacity = 0.45f;

	/** Size of the pages beside the active one, as a share of their full size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pages", meta = (ClampMin = "0.1", ClampMax = "1"))
	float NeighborScale = 0.94f;

	/** Drawn over the pages, around them. Usually only a focus ring: a page with nothing to focus leaves the focus to the carousel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pages")
	FPrismInteractiveLook Frame;

	/** An arrow button. Disabled is the look of an arrow that has no page on its side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows")
	FPrismInteractiveLook Arrow;

	/** Width and height of an arrow button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows", meta = (ClampMin = "0"))
	float ArrowSize = 44.f;

	/** Width and height of the arrow head inside its button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows")
	FPrismScalar ArrowHeadSize = FPrismScalar(FName(TEXT("Icon.Lg")), 24.f);

	/** Space between an arrow and the carousel's edge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows")
	FPrismScalar ArrowInset = FPrismScalar(FName(TEXT("Spacing.2")), 8.f);

	/** Width and height of a dot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (ClampMin = "0"))
	float DotSize = 8.f;

	/** Width of the active page's dot. It fills up while the carousel turns its pages by itself. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (ClampMin = "0"))
	float ActiveDotWidth = 32.f;

	/** Space between two dots. Dots and spaces shrink together when they do not all fit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (ClampMin = "0"))
	float DotSpacing = 10.f;

	/** Space between the pages and the row of dots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots")
	FPrismScalar DotsGap = FPrismScalar(FName(TEXT("Spacing.3")), 12.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots")
	FPrismColor DotColor;

	/** The dot under the pointer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots")
	FPrismColor HoveredDotColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots")
	FPrismColor ActiveDotColor;

	/** The player turns to another page. None is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName PageSound = TEXT("Sound.Tick");
};

/** A shared design for Prism Carousels: assign it to many and edit it once. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Carousel Style"))
class PRISMUI_API UPrismCarouselStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismCarouselLook Look;
};
