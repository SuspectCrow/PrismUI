#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismThemeRegistry.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "PrismScreenStack.generated.h"

/**
 * CommonUI's widget stack with a transition that comes from the theme.
 *
 * It behaves as Common Activatable Widget Stack does: Push Widget shows a screen, a screen that deactivates leaves, and
 * Transition Type says how they change (a fade, a slide or a zoom). How long that takes and its easing are theme tokens,
 * and with reduced motion screens change at once.
 */
UCLASS(meta = (DisplayName = "Prism Screen Stack"))
class PRISMUI_API UPrismScreenStack : public UCommonActivatableWidgetStack, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/** Changes the transition's time and easing. Set Transition Duration is CommonUI's and lasts until the theme changes. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Screen Stack")
	void SetTransition(const FPrismTransition& InTransition);

	/** The curve CommonUI has that is nearest to a theme's easing: it takes one of its own seven only. */
	static ETransitionCurve FindNearestCurve(const FPrismEasingCurve& Easing);

	//~ UWidget
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;

	void ApplyTransition();

	/** Time and easing of a change of screens. Half of the time the old screen leaves, half of it the new one comes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Transition")
	FPrismTransition Transition = FPrismTransition(FName(TEXT("Duration.Slow")), 0.3f, FName(TEXT("Easing.Standard")));

private:
	FPrismThemeBinding ThemeBinding;
};
