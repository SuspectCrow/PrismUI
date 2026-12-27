#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapePainter.h"
#include "Slate/PrismBarGeometry.h"
#include "Slate/PrismProgressRing.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class FActiveTimerHandle;

/**
 * A progress bar whose track, fill and buffer are three independent shapes.
 *
 * Thickness, padding and segments are plain numbers, not side effects of an image size. The widget ticks only while
 * something moves: an animated value change or the indeterminate marquee. At rest it has no timer.
 */
class PRISMUI_API SPrismProgressBar : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismProgressBar)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetTrackShape(const FPrismShapeDesc& InShape);
	void SetFillShape(const FPrismShapeDesc& InShape);
	void SetBufferShape(const FPrismShapeDesc& InShape);
	void SetLayout(const FPrismProgressLayout& InLayout);

	/** Sets the value (0..1). With a transition the fill moves there over time; an instant one jumps. */
	void SetPercent(float InPercent, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());
	void SetBufferPercent(float InPercent);
	void SetIndeterminate(bool bInIndeterminate);

	/** The value the fill currently shows (mid-way while animating). */
	float GetDisplayedPercent() const { return DisplayedPercent; }
	float GetTargetPercent() const { return TargetPercent; }
	bool IsAnimating() const { return bValueAnimating || bIndeterminate; }

	/** Moves animations forward. The active timer calls this; tests may call it directly. */
	void AdvanceTime(float DeltaTime);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** Something that is drawn changed. */
	void Redraw();
	void UpdateTimer();
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);

	/** Full pieces and cut pieces have different sizes, so each kind keeps its own cached mesh. */
	FPrismShapePainter TrackPainter;
	FPrismShapePainter FillPainter;
	FPrismShapePainter FillCutPainter;
	FPrismShapePainter BufferPainter;
	FPrismShapePainter BufferCutPainter;
	/** Draws all three when the shape is a ring. */
	FPrismProgressRing Ring;

	FPrismProgressLayout Layout;

	float DisplayedPercent = 0.f;
	float TargetPercent = 0.f;
	float StartPercent = 0.f;
	float BufferPercent = 0.f;
	FPrismResolvedTransition ValueTransition;
	float ValueElapsed = 0.f;
	bool bValueAnimating = false;

	bool bIndeterminate = false;
	/** Position of the marquee in its back-and-forth cycle, 0..2. */
	float MarqueePhase = 0.f;

	TWeakPtr<FActiveTimerHandle> Timer;
};
