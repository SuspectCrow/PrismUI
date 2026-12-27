#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "Core/PrismMotion.h"
#include "Core/PrismSideTokens.h"
#include "Core/PrismThemeRegistry.h"
#include "PrismReveal.generated.h"

class SPrismReveal;

/**
 * Opens and closes its content: it grows to the content's height or shrinks to nothing, and what is below it moves
 * along. The content is cut at the edge on the way, not squeezed; closed, it takes no clicks and no focus.
 *
 * A Prism Section that can be closed has one around its content, named "ContentReveal". Use it by itself for any
 * other part that opens, with Set Open.
 */
UCLASS(meta = (DisplayName = "Prism Reveal"))
class PRISMUI_API UPrismReveal : public UContentWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismReveal(const FObjectInitializer& ObjectInitializer);

	/** Opens or closes it. It jumps without Animate, and while it has not been on screen yet. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Reveal")
	void SetOpen(bool bInOpen, bool bAnimate = true);

	/** Whether it is open or on its way there. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Reveal")
	bool IsOpen() const { return bOpen; }

	/** Whether it is moving now. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Reveal")
	bool IsOpeningOrClosing() const;

	/** Space around the content, on every side: the sides' tokens are let go. It opens and closes with the content. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Reveal")
	void SetContentPadding(const FMargin& InPadding);
	void SetContentPadding(const FMargin& InPadding, const FPrismSideTokens& InTokens);
	const FMargin& GetContentPadding() const { return ContentPadding; }

	/** A theme number for each side of the content padding. A side with None keeps its number. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Reveal")
	void SetContentPaddingTokens(const FPrismSideTokens& InTokens);
	const FPrismSideTokens& GetContentPaddingTokens() const { return ContentPaddingTokens; }

	/** How it moves, from the next time it opens or closes. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Reveal")
	void SetTransition(const FPrismTransition& InTransition) { Transition = InTransition; }

	/** For tests and tools. */
	TSharedPtr<SPrismReveal> GetSlateReveal() const { return MyReveal; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
	virtual void OnDescendantSelectedByDesigner(UWidget* DescendantWidget) override;
	virtual void OnDescendantDeselectedByDesigner(UWidget* DescendantWidget) override;
#endif

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

	/** Whether it is open. In the designer a closed one opens while something inside it is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reveal")
	bool bOpen = true;

	/** Space around the content. It opens and closes with it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reveal")
	FMargin ContentPadding;

	/** A theme number token for each side of Content Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reveal")
	FPrismSideTokens ContentPaddingTokens;

	/** How it opens and closes. 0 seconds jumps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reveal")
	FPrismTransition Transition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));

private:
	/** Hands the content padding, its tokens resolved, to the Slate widget. */
	void ApplyContentPadding();

	/** Shows the state on the Slate widget. */
	void ApplyOpen(bool bAnimate);

	/** The designer is working on something inside. */
	bool bOpenForDesigner = false;

	TSharedPtr<SPrismReveal> MyReveal;
	FPrismThemeBinding ThemeBinding;
};
