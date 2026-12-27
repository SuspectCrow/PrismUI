#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismGradientPreset.generated.h"

/**
 * A gradient's colours, shared: the stops and how they blend. Fills and text gradients that use it take its colours
 * and keep their own type, angle, centre and radius, so one palette can run in any direction. Editing it updates
 * every widget that uses it right away, as other style assets do.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Gradient Preset"))
class PRISMUI_API UPrismGradientPreset : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	/** Black to white. */
	UPrismGradientPreset();

	/** The colours, each a theme token or a value, and where they sit: 0 is the start of the gradient, 1 the end. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradient")
	TArray<FPrismGradientStop> Stops;

	/** On: blend the colours the way Figma and CSS do (in sRGB). Off: blend in linear light. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradient")
	bool bBlendLikeFigma = true;
};
