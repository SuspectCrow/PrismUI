#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Core/PrismMotion.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Holds one widget and shows all, none or a part of its height, from the top down. How much is one number from 0 to 1
 * that can animate; the widget asks for that share of its content's height, so what is below it moves along.
 *
 * The content keeps its full size all the way: it is cut at the edge, not squeezed. It is cut only while it is part
 * shown, so focus rings and shadows of an open one are whole. Closed, the content is not laid out, drawn or focusable.
 */
class SPrismReveal : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismReveal)
		: _Open(true)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
		SLATE_ARGUMENT(bool, Open)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual ~SPrismReveal() override;

	void SetContent(const TSharedRef<SWidget>& InContent);

	/** Space around the content. It opens and closes with it. */
	void SetContentPadding(const FMargin& InPadding);

	/** Opens or closes. With a transition it moves there over time, from what is shown now; an instant one jumps. */
	void SetOpen(bool bInOpen, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());

	/** The share of the content's height shown right now. */
	float GetAmount() const { return Amount; }
	bool IsAnimating() const { return bAnimating; }

	/** Whether it was ever on screen. What nobody has seen yet has nothing to move from. */
	bool HasBeenPainted() const { return bPainted; }

	/** Moves the animation forward. The ticker calls this; tests may call it directly. */
	void AdvanceTime(float DeltaTime);

	//~ SWidget
	virtual void OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** Open and at rest: it is an ordinary holder then. */
	bool IsWhole() const { return !bAnimating && Amount == 1.f; }

	bool HandleTicker(float DeltaTime);
	void StopTicker();

	float Amount = 1.f;
	float TargetAmount = 1.f;
	float StartAmount = 1.f;
	float Elapsed = 0.f;
	bool bAnimating = false;
	mutable bool bPainted = false;
	FPrismResolvedTransition Transition;

	/**
	 * Not an active timer: those wait until their widget is drawn, and one scrolled out of view would keep its old
	 * height, and with it everything below, until somebody scrolled to it.
	 */
	FTSTicker::FDelegateHandle Ticker;
};
