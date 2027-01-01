#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Widgets/PrismStateShape.h"
#include "PrismIndicator.generated.h"

class SPrismToggleMark;
class UPrismToggleStyle;

/**
 * The part of a check box, radio button or switch that shows "on": a small shape with a mark inside it.
 *
 * It is a Prism State Shape, so the box or track has looks per state and animates between them. The Selected state
 * also turns the mark on: the check draws itself, the dot grows, the thumb slides. The mark takes the look's content
 * colour.
 *
 * Prism Check Box, Switch and Radio Button each contain one. Use it by itself in a Blueprint-made entry (a list row,
 * a settings line) and drive it with Set State, like any state shape.
 */
UCLASS(meta = (DisplayName = "Prism Indicator"))
class PRISMUI_API UPrismIndicator : public UPrismStateShape
{
	GENERATED_BODY()

public:
	UPrismIndicator(const FObjectInitializer& ObjectInitializer);

	/** Switches between check, radio and switch, and takes that kind's built-in look and size. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Indicator")
	void SetKind(EPrismIndicatorKind InKind);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Indicator")
	EPrismIndicatorKind GetKind() const { return Kind; }

	/** Uses a style asset for the look, the size and the mark. Null goes back to the indicator's own Style or Look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Indicator")
	void SetToggleStyle(UPrismToggleStyle* InStyle);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Indicator")
	UPrismToggleStyle* GetToggleStyle() const { return ToggleStyle; }

	/** Whether it was given a Style, a Look or a width and height other than its Kind's built-in ones. Its Toggle Style does not count. */
	bool HasOwnLook() const;

	TSharedPtr<SPrismToggleMark> GetSlateMark() const { return MyMark; }

	//~ UPrismStateShape
	virtual const FPrismInteractiveLook& GetEffectiveLook() const override;

	//~ UWidget
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UPanelWidget: the mark is the content; a child widget would replace it.
	virtual void OnSlotAdded(UPanelSlot* InSlot) override {}
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override {}

	//~ UPrismShapeBase
	virtual void ApplyAppearance(bool bAnimate) override;

	/** The built-in look and size of the current kind. */
	void ApplyKindDefaults();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	EPrismIndicatorKind Kind = EPrismIndicatorKind::Check;

	/**
	 * A shared design: the look, the size and the mark, with icons if wanted. It comes before the Style and the Look here,
	 * and before the Size. A Prism Check Box, Switch or Radio Button around this gives it its own Prism Style.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismToggleStyle> ToggleStyle;

	TSharedPtr<SPrismToggleMark> MyMark;

private:
	/** Hands the style's icons and measurements to the mark. */
	void ApplyMarkLook();

	/** What the last warning about an icon said, to log it once. */
	FString ReportedProblem;
};
