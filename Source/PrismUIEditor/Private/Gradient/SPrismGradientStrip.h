#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

class FPrismGradientEditSession;
class FPrismGradientModel;
struct FPrismGradientView;

/**
 * A gradient from left to right, as the shapes blend it. With a view its stops stand above it, each a square of its
 * colour: a click on the strip adds one, a drag moves one, a double click picks its colour, a right click opens its menu.
 */
class SPrismGradientStrip : public SLeafWidget
{
public:
	DECLARE_DELEGATE_OneParam(FOnMenu, const FPointerEvent& /*Click*/);

	SLATE_BEGIN_ARGS(SPrismGradientStrip) {}
		/** Whose stops can be edited here. Without it the strip only shows the gradient. */
		SLATE_ARGUMENT(TSharedPtr<FPrismGradientView>, View)
		/** Opens the menu of the selected stops. */
		SLATE_EVENT(FOnMenu, OnMenu)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientModel>& InModel);

	/** Where a place along the gradient is on the strip, and the other way round. */
	float ToX(float Position, float Width) const;
	float ToPosition(float X, float Width) const;

	//~ Begin SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;
	//~ End SWidget

private:
	TSharedPtr<FPrismGradientEditSession> GetSession() const;
	/** From 0 to 1, or as far as the stops go. It stays as it is while a stop is dragged: the stop would run away from the mouse. */
	FFloatInterval GetRange() const;
	/** The stop whose square is under a point, or INDEX_NONE. A selected one lies on top. */
	int32 FindStop(FVector2f Point, float Width) const;
	void PaintGradient(const FGeometry& Area, FSlateWindowElementList& OutDrawElements, int32 LayerId, ESlateDrawEffect Effects) const;
	int32 PaintStops(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, ESlateDrawEffect Effects) const;
	void EndDrag();

	TSharedPtr<FPrismGradientModel> Model;
	TSharedPtr<FPrismGradientView> View;
	FOnMenu OnMenu;
	mutable FFloatInterval Range = FFloatInterval(0.f, 1.f);
	int32 Dragged = INDEX_NONE;
	FVector2D DragStart = FVector2D::ZeroVector;
	/** From the mouse to the middle of the stop it took hold of. */
	float DragOffset = 0.f;
	bool bDragStarted = false;
};
