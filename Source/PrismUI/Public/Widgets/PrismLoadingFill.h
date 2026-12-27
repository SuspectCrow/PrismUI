#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "PrismLoadingFill.generated.h"

class SPrismLoadingFill;
class UPrismShapeBase;

/**
 * The fill of a Prism Button whose Busy Mode is Fill: it grows from the left with Set Loading Progress. A button that
 * is clicked by holding it (Requires Hold) shows the hold with it too.
 *
 * Prism Button makes its own. In a Blueprint button, name one "LoadingFill" and put it inside the Background, over the
 * whole of it (an Overlay with Fill alignment): it takes the background's corners and its content colour.
 */
UCLASS(meta = (DisplayName = "Prism Loading Fill"))
class PRISMUI_API UPrismLoadingFill : public UWidget
{
	GENERATED_BODY()

public:
	UPrismLoadingFill(const FObjectInitializer& ObjectInitializer);

	/** How much is done, 0..1. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Loading Fill")
	void SetProgress(float InProgress);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Loading Fill")
	float GetProgress() const { return Progress; }

	/** The shape whose corners the fill takes: the button's background. */
	void SetShapeSource(UPrismShapeBase* InShape);

	/** Draws the fill in another look for a while: the button's, for a hold. Without a colour it keeps the content colour. */
	void SetLookOverride(const TOptional<FLinearColor>& InColor, float InOpacity);

	/** Goes back to the content colour and the Opacity set here. */
	void ClearLookOverride();

	TSharedPtr<SPrismLoadingFill> GetSlateFill() const { return MyFill; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Fill", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Progress = 0.f;

	/** Share of the content colour's strength the fill is drawn with. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading Fill", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Opacity = 0.25f;

private:
	void ApplyLook();

	TOptional<FLinearColor> ColorOverride;
	TOptional<float> OpacityOverride;
	TWeakObjectPtr<UPrismShapeBase> ShapeSource;
	TSharedPtr<SPrismLoadingFill> MyFill;
};
