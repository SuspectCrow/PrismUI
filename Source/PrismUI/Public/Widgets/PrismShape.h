#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Widgets/PrismShapeBase.h"
#include "PrismShape.generated.h"

class UPrismShapeStyle;

/**
 * A shape with one optional child: background, card, panel, divider, image frame.
 *
 * Draws fills (colour, gradient, image), per-corner radii, any number of strokes (inside, centre, outside, per side),
 * drop and inner shadows and background blur, all in one widget with no material. Size limits are built in, so it
 * does not need a Size Box around it.
 */
UCLASS(meta = (DisplayName = "Prism Shape"))
class PRISMUI_API UPrismShape : public UPrismShapeBase
{
	GENERATED_BODY()

public:
	UPrismShape(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetStyle(UPrismShapeStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetAppearance(const FPrismShapeAppearance& InAppearance);

	/** Replaces the fills with one colour. The quick way to recolour a simple shape at runtime. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetFillColor(const FPrismColor& InColor);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Shape")
	UPrismShapeStyle* GetStyle() const { return Style; }

	UFUNCTION(BlueprintPure, Category = "Prism UI|Shape")
	const FPrismShapeAppearance& GetAppearance() const { return Appearance; }

protected:
	//~ UPrismShapeBase
	virtual void ApplyAppearance(bool bAnimate) override;

	/** A shared look. When set, it is used instead of the Appearance below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismShapeStyle> Style;

	/** This widget's own look. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismShapeAppearance Appearance;
};
