#pragma once

#include "CoreMinimal.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientLine.h"
#include "Widgets/SLeafWidget.h"

/**
 * The gradient of the open gradient window on the shape itself: its line, ellipse or ring, with the stops beside it.
 * It covers the whole designer, but only takes the mouse on what it draws: everywhere else the designer works as always.
 */
class SPrismGradientLine : public SLeafWidget
{
public:
	/** Null while there is nothing to show here. */
	DECLARE_DELEGATE_RetVal(TSharedPtr<FPrismGradientEditSession>, FGetSession);

	SLATE_BEGIN_ARGS(SPrismGradientLine) {}
		SLATE_EVENT(FGetSession, Session)
		/** The box the gradient spans, in this widget's space. */
		SLATE_ATTRIBUTE(FPrismGradientBox, Box)
		/** The size of the surface it covers. */
		SLATE_ATTRIBUTE(FVector2D, SurfaceSize)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** What is under a point, and for a stop which one. */
	EPrismGradientPart FindPart(const FVector2D& Point, int32& OutStop) const;
	/** The middle of a stop's colour square. */
	FVector2D GetSquare(int32 Index) const;
	/** Around a stop's colour, and its dot: grey while the stops are a preset's, which only Detach lets change here. */
	FLinearColor GetStopColor(int32 Index) const;
	/** The middle of a handle; not for a stop or the line. */
	FVector2D GetHandle(EPrismGradientPart Handle) const;

	//~ Begin SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return SurfaceSize.Get(); }
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& KeyEvent) override;
	//~ End SWidget

private:
	/** What is drawn, read once for each use. */
	struct FScene
	{
		TSharedPtr<FPrismGradientEditSession> Session;
		FPrismGradientShape Shape;
		FPrismGradientBox Box;
		FVector2D Anchor;
		/** The positions of a linear gradient's ends, and how far a radial one's line goes. */
		FFloatInterval Ends;

		bool IsValid() const { return Session.IsValid() && Box.IsValid(); }
		/** The point of a position, on the surface. */
		FVector2D GetPoint(float Position) const;
		/** Along the gradient at a position, one unit long. */
		FVector2D GetDirection(float Position) const;
		FVector2D GetSquare(float Position) const;
		FVector2D GetHandle(EPrismGradientPart Handle) const;
		TConstArrayView<EPrismGradientPart> GetHandles() const;
		FFloatInterval GetLine() const;
	};

	FScene Read() const;
	EVisibility FindVisibility() const;
	void EndDrag();

	FGetSession GetSession;
	TAttribute<FPrismGradientBox> Box;
	TAttribute<FVector2D> SurfaceSize;

	EPrismGradientPart Dragged = EPrismGradientPart::None;
	int32 DraggedStop = INDEX_NONE;
	bool bDragStarted = false;
	FVector2D DragStart = FVector2D::ZeroVector;
	/** From the mouse to the point it moves. */
	FVector2D DragOffset = FVector2D::ZeroVector;
	/** The gradient and its line as they were when the drag began. */
	FPrismGradientEdit Before;
	FVector2D AnchorBefore = FVector2D::ZeroVector;
};
