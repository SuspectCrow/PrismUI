#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapePainter.h"
#include "Rendering/PrismVisualState.h"
#include "Widgets/Layout/SScrollBar.h"

class FActiveTimerHandle;

/** Measurements and behaviour of a Prism scroll bar, resolved to plain values. */
struct FPrismScrollBarLayout
{
	/** Thickness of the track and the thumb at rest. */
	float Thickness = 6.f;

	/** Thickness under the pointer or while the thumb is dragged. */
	float HoverThickness = 6.f;

	/** Space between the bar's edges and its track. */
	FMargin Padding = FMargin(2.f);

	EPrismScrollBarVisibility Visibility = EPrismScrollBarVisibility::WhenNeeded;

	/** Auto Hide: seconds after the last scroll, or after the pointer leaves, before the bar fades out. */
	float AutoHideDelay = 1.f;

	/** How thickness and opacity move. */
	FPrismResolvedTransition Transition;

	/** The size across the bar: the larger thickness and the padding on both sides. */
	float GetCrossSize(EOrientation Orientation) const;
};

/**
 * A scroll bar drawn with two Prism shapes, a track and a thumb.
 *
 * It is the engine's scroll bar underneath, so a scroll box or a list drives it the usual way (through
 * ExternalScrollbar) and dragging, clicking on the track and the drag focus behave exactly as the engine's. Only the
 * drawing is Prism's: the engine's own pieces are given an empty style, and the track and thumb are painted over them
 * at the same place. The thumb's look comes from the owner as a visual state.
 *
 * Under the pointer and while dragged the bar can grow from Thickness to Hover Thickness; it always takes the larger
 * of the two, so growing never moves the content. In Auto Hide it fades out a while after the last scroll and fades
 * back in on the next scroll or under the pointer. Nothing ticks: a timer runs only while something moves.
 */
class PRISMUI_API SPrismScrollBar : public SScrollBar
{
public:
	SLATE_BEGIN_ARGS(SPrismScrollBar)
		: _Orientation(Orient_Vertical)
	{
	}
		SLATE_ARGUMENT(EOrientation, Orientation)
		/** The pointer entered or left the bar, or a drag began or ended: the owner should update the thumb's look. */
		SLATE_EVENT(FSimpleDelegate, OnInteractionChanged)
		/** The scroll position or the visible share changed. */
		SLATE_EVENT(FSimpleDelegate, OnStateChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Who hears that the scroll position or the visible share changed (one listener, replacing the argument's). */
	void SetOnStateChanged(const FSimpleDelegate& InHandler) { OnStateChanged = InHandler; }

	/** Who hears that hover or dragging started or stopped (one listener, replacing the argument's). */
	void SetOnInteractionChanged(const FSimpleDelegate& InHandler) { OnInteractionChanged = InHandler; }

	void SetLayout(const FPrismScrollBarLayout& InLayout);
	const FPrismScrollBarLayout& GetLayout() const { return Layout; }

	void SetTrackShape(const FPrismShapeDesc& InShape);

	/** Changes the thumb's look. With a transition it moves there over time. */
	void SetThumbState(const FPrismVisualState& InState, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());
	const FPrismVisualState& GetThumbState() const { return ThumbCurrent; }

	bool IsDraggingThumb() const { return bDraggingThumb; }

	/** The pointer is over the bar or the thumb is being dragged. */
	bool IsInteracting() const;

	/** Opacity the bar is drawn with: below 1 only while Auto Hide fades it. */
	float GetCurrentOpacity() const { return Opacity.Value; }

	/** Thickness the track and thumb are drawn with right now. */
	float GetCurrentThickness() const { return CurrentThickness.Value; }

	/** Something is still moving: the thumb's look, the thickness, the fade, or the wait before Auto Hide fades. */
	bool IsAnimating() const;

	/** Moves every animation forward. The bar's own timer calls this; tests call it with chosen steps. */
	void Advance(float DeltaTime);

	/**
	 * Where the track and the thumb go in a bar of a given size, in the bar's local space. The thumb's span along the
	 * bar is the engine's own (FTrackSizeInfo), so what is drawn is where the engine hit-tests. A thumb that would
	 * fill the whole track (nothing to scroll) comes back empty.
	 */
	static void ComputeRects(const FPrismScrollBarLayout& InLayout, EOrientation InOrientation, FVector2f BarSize, float InThickness, float MinThumbSize,
		float OffsetFraction, float ThumbSizeFraction, FSlateRect& OutTrack, FSlateRect& OutThumb);

	//~ SScrollBar
	virtual void SetState(float InOffsetFraction, float InThumbSizeFraction, bool bCallOnUserScrolled = false) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	/** A number that eases from one value to another. */
	struct FTween
	{
		float Value = 0.f;
		float From = 0.f;
		float To = 0.f;
		float Elapsed = 0.f;
		FPrismResolvedTransition Transition;
		bool bActive = false;

		void Snap(float InValue);
		void Retarget(float InTo, const FPrismResolvedTransition& InTransition);
		void Advance(float DeltaTime);
	};

	void HandleInteractionChanged();

	/** Auto Hide: shows the bar and starts the wait before it fades again. */
	void Reveal();

	float GetTargetThickness() const;
	void EnsureTimer();
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);

	FPrismScrollBarLayout Layout;
	FPrismShapePainter TrackPainter;
	FPrismShapePainter ThumbPainter;

	FPrismVisualState ThumbCurrent;
	FPrismVisualTransition ThumbTransition;
	FPrismVisualState ThumbScratch;

	FTween Opacity;
	FTween CurrentThickness;

	/** Auto Hide: seconds since the last scroll or since the pointer left. */
	float IdleTime = 0.f;

	TWeakPtr<FActiveTimerHandle> Timer;
	FSimpleDelegate OnInteractionChanged;
	FSimpleDelegate OnStateChanged;
};
