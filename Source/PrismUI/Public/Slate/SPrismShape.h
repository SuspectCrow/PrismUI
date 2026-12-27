#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapePainter.h"
#include "Rendering/PrismVisualState.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class FActiveTimerHandle;

/**
 * A shape with optional content inside it: the Slate widget behind UPrismShape and the background of most Prism
 * widgets. Think SBorder, drawn by FPrismShapePainter, with size limits built in.
 *
 * It can also move from one look to another over time (TransitionTo). While a transition runs the widget has an
 * active timer; when it ends the timer is gone, so a widget at rest is never ticked.
 */
class PRISMUI_API SPrismShape : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismShape)
		: _HAlign(HAlign_Fill)
		, _VAlign(VAlign_Fill)
		, _Padding(FMargin(0.f))
		, _PixelSnapping(true)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_ARGUMENT(FPrismShapeDesc, Shape)
		SLATE_ARGUMENT(EHorizontalAlignment, HAlign)
		SLATE_ARGUMENT(EVerticalAlignment, VAlign)
		SLATE_ARGUMENT(FMargin, Padding)
		SLATE_ARGUMENT(FPrismSizeConstraints, SizeConstraints)
		SLATE_ARGUMENT(bool, PixelSnapping)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/**
	 * Changes the shape at once, leaving content colour and transform alone. Ends a running transition.
	 * Does nothing, and invalidates nothing, when the shape is the same as before.
	 */
	void SetShape(const FPrismShapeDesc& InShape);

	/** The shape as it is drawn right now (mid-way values while a transition runs). */
	const FPrismShapeDesc& GetShape() const { return Painter.GetShape(); }

	/** Changes shape, content colour and transform at once. Ends a running transition. */
	void SetVisualState(const FPrismVisualState& InState);

	/**
	 * Moves to a new look over time, starting from whatever is shown now: calling it in the middle of another
	 * transition blends from the current in-between look. An instant transition is the same as SetVisualState.
	 */
	void TransitionTo(const FPrismVisualState& InState, const FPrismResolvedTransition& InTransition);

	/** The look as it is drawn right now. */
	const FPrismVisualState& GetVisualState() const { return Current; }

	/** The look the widget is at or on its way to. */
	const FPrismVisualState& GetTargetVisualState() const { return Transition.IsActive() ? Transition.GetTarget() : Current; }

	bool IsTransitioning() const { return Transition.IsActive(); }

	/** Moves a running transition forward. The active timer calls this; tests and tools may call it directly. */
	void AdvanceTransition(float DeltaTime);

	void SetContent(const TSharedRef<SWidget>& InContent);
	void SetHAlign(EHorizontalAlignment InHAlign);
	void SetVAlign(EVerticalAlignment InVAlign);
	void SetPadding(const FMargin& InPadding);
	void SetSizeConstraints(const FPrismSizeConstraints& InConstraints);
	void SetPixelSnapping(bool bInPixelSnapping);

	const FPrismShapePainter& GetPainter() const { return Painter; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** Shows a state: updates the painter, the content colour and the render transform, each only when it changed. */
	void ApplyVisualState(const FPrismVisualState& InState);
	void StopTransition();
	EActiveTimerReturnType HandleTransitionTimer(double CurrentTime, float DeltaTime);

	FPrismShapePainter Painter;
	FPrismSizeConstraints SizeConstraints;

	/** What is shown now. Its Shape mirrors the painter's. */
	FPrismVisualState Current;
	FPrismVisualTransition Transition;
	/** Reused by AdvanceTransition so an animating widget does not allocate each frame. */
	FPrismVisualState Scratch;
	TWeakPtr<FActiveTimerHandle> TransitionTimer;
};
