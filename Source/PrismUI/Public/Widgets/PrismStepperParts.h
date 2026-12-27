#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Widgets/PrismButtonBase.h"
#include "PrismStepperParts.generated.h"

class SPrismStepperPips;
class UPrismIndicator;
class UPrismStateShape;
struct FPrismStepperLook;

/**
 * An arrow of a Prism Stepper: a small button with an arrow head, designed by the stepper's look. The stepper turns the
 * one named NextButton to the right.
 *
 * For an arrow of another kind (an icon, a "-" and a "+"), use a Prism Button with the same name instead.
 */
UCLASS(meta = (DisplayName = "Prism Stepper Arrow"))
class PRISMUI_API UPrismStepperArrow : public UPrismButtonBase
{
	GENERATED_BODY()

public:
	UPrismStepperArrow(const FObjectInitializer& ObjectInitializer);

	/** Turns the arrow head to the right, or back to the left. */
	void SetPointsRight(bool bInPointsRight);
	bool PointsRight() const { return bPointsRight; }

	UPrismStateShape* GetBackground() const { return Background; }
	UPrismIndicator* GetArrowHead() const { return ArrowHead; }

	//~ UPrismButtonBase
	virtual bool UsesForegroundColor() const override;

protected:
	//~ UPrismButtonBase
	virtual void BuildDefaultWidgetTree() override;
	virtual void RefreshStyle() override;
	virtual void ApplyStates(EPrismWidgetState States, bool bAnimate) override;

	UPROPERTY(Transient, meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient, meta = (BindWidgetOptional))
	TObjectPtr<UPrismIndicator> ArrowHead;

private:
	bool bPointsRight = false;
};

/**
 * The position dots of a Prism Stepper: one per option, the selected one in another colour. The stepper fills it and
 * its look designs it; a stepper Blueprint without one shows no dots.
 */
UCLASS(meta = (DisplayName = "Prism Stepper Pips"))
class PRISMUI_API UPrismStepperPips : public UWidget
{
	GENERATED_BODY()

public:
	UPrismStepperPips(const FObjectInitializer& ObjectInitializer);

	/** How many dots, and which one is the selected one (-1 for none). */
	void SetPosition(int32 InCount, int32 InSelected);
	int32 GetCount() const { return Count; }
	int32 GetSelected() const { return Selected; }

	/** Takes size, spacing and colours from the stepper's look. */
	void ApplyLook(const FPrismStepperLook& Look);

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	int32 Count = 0;
	int32 Selected = INDEX_NONE;
	float PipSize = 0.f;
	float Spacing = 0.f;
	FLinearColor Color = FLinearColor::White;
	FLinearColor SelectedColor = FLinearColor::White;

	TSharedPtr<SPrismStepperPips> MyPips;
};
