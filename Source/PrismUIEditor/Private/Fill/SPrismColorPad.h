#pragma once

#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"

struct FPrismHsv;

/** What a press or a drag on a pad does. */
struct FPrismPadArgs
{
	/** Where the handle is, 0 to 1 from the top left. Unset: no handle. */
	TFunction<TOptional<FVector2f>()> Get;
	TFunction<void(const FVector2f&)> Set;
	/** Around the values of one press. */
	TFunction<void()> Begin;
	TFunction<void()> End;
};

/** A box to pick a place in with the mouse. Each kind of colour control draws its own inside. */
class SPrismColorPad : public SLeafWidget
{
public:
	virtual ~SPrismColorPad() override;

	//~ Begin SWidget
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override;
	//~ End SWidget

protected:
	void Finish();
	int32 PaintHandle(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer, const FLinearColor& Color, float Size) const;

	FPrismPadArgs Args;

private:
	void Pick(const FGeometry& Geometry, const FPointerEvent& Event);

	bool bDragging = false;
};

/** Saturation from left to right and value from bottom to top, in one hue. */
class SPrismColorArea : public SPrismColorPad
{
public:
	SLATE_BEGIN_ARGS(SPrismColorArea) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TFunction<const FPrismHsv&()> InGetColor, FPrismPadArgs InPad);

	virtual int32 OnPaint(const FPaintArgs& PaintArgs, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer,
		const FWidgetStyle& Style, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float) const override;

private:
	TFunction<const FPrismHsv&()> GetColor;
};

/** One line of colours with a round handle: every hue, or a colour from see-through to opaque. */
class SPrismColorTrack : public SPrismColorPad
{
public:
	SLATE_BEGIN_ARGS(SPrismColorTrack) : _bChecker(false) {}
		/** A checkerboard below the colours. */
		SLATE_ARGUMENT(bool, bChecker)
	SLATE_END_ARGS()

	/** ColorAt: the colour at a share of the line, 0 to 1. */
	void Construct(const FArguments& InArgs, TFunction<FLinearColor(float)> InColorAt, FPrismPadArgs InPad);

	virtual int32 OnPaint(const FPaintArgs& PaintArgs, const FGeometry& Geometry, const FSlateRect& Culling, FSlateWindowElementList& Out, int32 Layer,
		const FWidgetStyle& Style, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float) const override;

private:
	TFunction<FLinearColor(float)> ColorAt;
	bool bChecker = false;
};
