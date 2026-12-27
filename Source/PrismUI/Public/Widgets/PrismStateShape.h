#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Styles/PrismLook.h"
#include "Widgets/PrismShapeBase.h"
#include "PrismStateShape.generated.h"

class UPrismInteractiveStyle;

/**
 * A shape that changes its look with interaction state and animates between the looks.
 *
 * It does not watch the mouse itself: whoever owns the interaction tells it which states are active. Prism Button
 * does that for its background; a CommonUI button, a list entry or a tab made in Blueprint can do the same from its
 * hover, press and selection events (Set State). That keeps one look-and-animation system for every kind of control.
 */
UCLASS(meta = (DisplayName = "Prism State Shape"))
class PRISMUI_API UPrismStateShape : public UPrismShapeBase
{
	GENERATED_BODY()

public:
	UPrismStateShape(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|State Shape")
	void SetStyle(UPrismInteractiveStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|State Shape")
	void SetLook(const FPrismInteractiveLook& InLook);

	/** Turns one state on or off. bAnimate false jumps to the new look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|State Shape")
	void SetState(EPrismWidgetState State, bool bActive, bool bAnimate = true);

	/** Replaces all active states at once. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|State Shape")
	void SetStates(UPARAM(meta = (Bitmask, BitmaskEnum = "/Script/PrismUI.EPrismWidgetState")) int32 InStates, bool bAnimate = true);

	UFUNCTION(BlueprintPure, Category = "Prism UI|State Shape")
	bool HasState(EPrismWidgetState State) const;

	/** C++ form of SetStates. */
	void SetStateFlags(EPrismWidgetState InStates, bool bAnimate = true);
	EPrismWidgetState GetStateFlags() const { return States; }

	UFUNCTION(BlueprintPure, Category = "Prism UI|State Shape")
	UPrismInteractiveStyle* GetStyle() const { return Style; }

	/** The look in use: the style asset's when one is set, otherwise this widget's own. */
	virtual const FPrismInteractiveLook& GetEffectiveLook() const;

	//~ UWidget
	virtual void SynchronizeProperties() override;

protected:
	//~ UPrismShapeBase
	virtual void ApplyAppearance(bool bAnimate) override;

	/** A shared set of looks. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismInteractiveStyle> Style;

	/** This widget's own looks. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismInteractiveLook Look;

#if WITH_EDITORONLY_DATA
	/** States to show in the designer, to check hover, press and the rest without running the game. Not used at runtime. */
	UPROPERTY(EditAnywhere, Category = "Preview", meta = (Bitmask, BitmaskEnum = "/Script/PrismUI.EPrismWidgetState"))
	int32 PreviewStates = 0;
#endif

	EPrismWidgetState States = EPrismWidgetState::None;
};
