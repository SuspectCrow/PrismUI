#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "PrismEdgeFade.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapePainter.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class SPrismScrollBar;

/** Asks scrolled content to move by an amount in Slate units, positive towards the end. The content stops at its ends. */
DECLARE_DELEGATE_OneParam(FPrismOnScrollBy, float /*SlateUnits*/);

/**
 * Strips over the content at the edges that have more beyond them. Drawn above the content and below the bar, never
 * hit-tested. Each strip fades in over its own depth as its edge scrolls away, so it is gone at the very start and end.
 *
 * With the Fade effect a strip draws no shape: the content under it fades out to what is behind the scroll box. That takes
 * a copy of the ground made before the content is drawn, by the widget from MakeBehind.
 */
class PRISMUI_API SPrismScrollEdges : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismScrollEdges)
	{
	}
		/** The bar whose state says how far the content is from each edge. */
		SLATE_ARGUMENT(TSharedPtr<SPrismScrollBar>, ScrollBar)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Start is the top (or left) strip, End the bottom (or right) one. Size is their depth; 0 or bEnabled false draws none. */
	void SetEdges(bool bInEnabled, const FPrismShapeDesc& InStart, const FPrismShapeDesc& InEnd, float InSize, EOrientation InOrientation);

	/** Whether the strips fade the content out instead of drawing the shapes given to SetEdges. */
	void SetFade(bool bInFade);
	bool IsFade() const { return bFade; }

	/** Paints the strips again, on both sides of the content. */
	void InvalidateStrips();

	/** The part of the fade that goes behind the content, in the same place and size as this widget. */
	TSharedRef<SWidget> MakeBehind();

	/** Paints that part. */
	void PaintBehind(const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;

	/** Whether strips are drawn at all (they still fade with the scroll position). */
	bool AreEdgesShown() const { return bEnabled && Size > 0.f; }
	float GetEdgeSize() const { return Size; }
	const FPrismShapeDesc& GetStartShape() const { return StartPainter.GetShape(); }
	const FPrismShapeDesc& GetEndShape() const { return EndPainter.GetShape(); }

	/**
	 * Opacity of each strip: the content's distance from that edge, in Slate units, over the strip's depth, clamped to
	 * 0..1. The distances come from the bar's fractions and the length of the view.
	 */
	static void ComputeOpacities(float DistanceFromStart, float DistanceFromEnd, float ThumbSizeFraction, float ViewLength, float Size, float& OutStart, float& OutEnd);

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

private:
	/** Where the strips are now and how much of each shows. */
	struct FStrips
	{
		float StartOpacity = 0.f;
		float EndOpacity = 0.f;
		FVector2f Size = FVector2f::ZeroVector;
		FVector2f EndPosition = FVector2f::ZeroVector;
	};
	bool ComputeStrips(const FGeometry& AllottedGeometry, FStrips& Out) const;

	/** A strip for the fade. The end one's outer edge is its far one. */
	FPrismEdgeFade::FStrip MakeFadeStrip(const FGeometry& AllottedGeometry, const FStrips& Strips, bool bEnd, const FSlateRect& Clip) const;

	TWeakPtr<SPrismScrollBar> ScrollBar;
	TWeakPtr<SWidget> Behind;
	mutable FPrismEdgeFade StartFade;
	mutable FPrismEdgeFade EndFade;
	bool bFade = false;
	FPrismShapePainter StartPainter;
	FPrismShapePainter EndPainter;
	float Size = 0.f;
	EOrientation Orientation = Orient_Vertical;
	bool bEnabled = false;
};

/**
 * Puts scrolled content and its Prism scroll bar together: the bar beside the content, or over its edge, and the edge
 * strips over the content.
 *
 * The content is the engine's own scrolling widget (a scroll box, or a list's rows) given the bar as its external
 * scroll bar, so it scrolls, animates and handles focus exactly as the engine's does. This widget lays them out and
 * turns the right stick into OnScrollBy calls.
 */
class PRISMUI_API SPrismScrollFrame : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismScrollFrame)
	{
	}
		/** The widget that scrolls: the bar's fractions describe it. */
		SLATE_ARGUMENT(TSharedPtr<SWidget>, Content)
		SLATE_ARGUMENT(TSharedPtr<SPrismScrollBar>, ScrollBar)
		/** Moves the content; the right stick scrolls through it. */
		SLATE_EVENT(FPrismOnScrollBy, OnScrollBy)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Lays the bar out beside the content or over its edge, Gap apart. Rebuilds the layout only when something changed. */
	void SetPlacement(EPrismScrollBarPlacement InPlacement, float InGap, EOrientation InOrientation);

	EPrismScrollBarPlacement GetPlacement() const { return Placement; }
	TSharedPtr<SWidget> GetContent() const { return Content; }
	TSharedPtr<SPrismScrollBar> GetScrollBar() const { return ScrollBar; }
	TSharedPtr<SPrismScrollEdges> GetEdges() const { return Edges; }

	/**
	 * Scrolling with the gamepad's right stick (up and down, or left and right for a horizontal box) while focus is in
	 * the scroll box or on it. Speed is in Slate units per second at full tilt, so it is the same at any frame rate.
	 */
	void SetRightStick(bool bInEnabled, float InSpeed);

	/** The stick's tilt past the dead zone, -1..1, as the last analog event left it. */
	float GetStickTilt() const { return StickTilt; }

	/** Scrolls by the stick's tilt for DeltaTime seconds. The frame's own timer calls this; tests call it directly. */
	void AdvanceStick(float DeltaTime);

	/** A raw stick value with the dead zone taken out and the rest stretched back to -1..1. */
	static float ApplyDeadZone(float Value);

	//~ SWidget
	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent) override;
	virtual void OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;

private:
	void RebuildLayout();
	void StopStick();
	EActiveTimerReturnType HandleStickTimer(double CurrentTime, float DeltaTime);

	bool bRightStick = false;
	float StickSpeed = 0.f;
	float StickTilt = 0.f;
	TWeakPtr<FActiveTimerHandle> StickTimer;

	TSharedPtr<SWidget> Content;
	TSharedPtr<SPrismScrollBar> ScrollBar;
	FPrismOnScrollBy OnScrollBy;
	TSharedPtr<SPrismScrollEdges> Edges;
	TSharedPtr<SWidget> BehindContent;
	EPrismScrollBarPlacement Placement = EPrismScrollBarPlacement::Beside;
	EOrientation Orientation = Orient_Vertical;
	float Gap = 0.f;
};
