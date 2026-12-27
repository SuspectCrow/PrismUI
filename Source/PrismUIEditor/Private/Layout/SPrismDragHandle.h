#pragma once

#include "CoreMinimal.h"
#include "Layout/PrismNumberBox.h"
#include "Widgets/SCompoundWidget.h"

/**
 * An icon or letter that changes a number when it is dragged sideways, as in Figma: a step for each pixel, ten with Shift,
 * a tenth with Ctrl. A drag is one undo step, and a click changes nothing. Without a number there is nothing to drag.
 */
class SPrismDragHandle : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismDragHandle) {}
		SLATE_DEFAULT_SLOT(FArguments, Content)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TSharedRef<const FPrismNumberBoxArgs> InNumber);
	virtual ~SPrismDragHandle() override;

	//~ SWidget
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;

private:
	void Finish();

	TSharedPtr<const FPrismNumberBoxArgs> Number;
	/** The number the drag counts from. */
	float Start = 0.f;
	/** Where the mouse goes back to. */
	FVector2D PressedAt = FVector2D::ZeroVector;
	/** What the mouse added so far, before rounding. */
	float Travel = 0.f;
	bool bPressed = false;
	bool bDragging = false;
};
