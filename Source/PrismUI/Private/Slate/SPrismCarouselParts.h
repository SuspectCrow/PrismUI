#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Core/PrismEnums.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SLeafWidget.h"

class SPrismShape;
class SPrismToggleMark;
class UPrismTheme;
struct FPrismInteractiveLook;

DECLARE_DELEGATE_OneParam(FPrismOnCarouselDotClicked, int32 /*Page*/);

/** An arrow of a Prism Carousel: a button for the mouse that never takes the focus. */
class SPrismCarouselArrow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismCarouselArrow)
		: _PointsRight(false)
	{
	}
		SLATE_ARGUMENT(bool, PointsRight)
		SLATE_EVENT(FSimpleDelegate, OnClicked)
		/** Hovered or pressed changed: the owner should set the look again. */
		SLATE_EVENT(FSimpleDelegate, OnInteractionChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetLook(const FPrismInteractiveLook& Look, float Size, float HeadSize, const UPrismTheme* Theme, bool bAnimate);
	EPrismWidgetState GetStates() const;

	//~ SWidget
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;

private:
	TSharedPtr<SPrismShape> Shape;
	TSharedPtr<SPrismToggleMark> Head;
	FSimpleDelegate OnClicked;
	FSimpleDelegate OnInteractionChanged;
	bool bPressed = false;
};

/** Sizes and colours of the dots, resolved to plain values. */
struct FPrismCarouselDotsLook
{
	float Size = 0.f;
	float ActiveWidth = 0.f;
	float Spacing = 0.f;
	FLinearColor Color = FLinearColor::White;
	FLinearColor HoveredColor = FLinearColor::White;
	FLinearColor ActiveColor = FLinearColor::White;
};

/**
 * The dots of a Prism Carousel, one for each page. The active one is wide, and the width goes from dot to dot with the
 * pages. While the carousel turns its pages by itself the active dot fills up with the time.
 */
class SPrismCarouselDots : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismCarouselDots)
	{
	}
		SLATE_EVENT(FPrismOnCarouselDotClicked, OnDotClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetLook(const FPrismCarouselDotsLook& InLook);

	/** How many pages, where the strip of pages stands, and the share of the time that is over (unset: no time runs). */
	void SetPosition(int32 InCount, float InPosition, bool bInWrap, const TOptional<float>& InProgress);
	const TOptional<float>& GetProgress() const { return Progress; }

	/** The middle of a dot in a row of this size. */
	FVector2f GetDotCenter(int32 Index, const FVector2f& RowSize) const;

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** How much of an active dot a dot is, 0 to 1. All of them together are always 1, so the row keeps its width. */
	float GetActivity(int32 Index) const;
	/** Left edge and width of a dot in a row this wide. */
	void GetDotSpan(int32 Index, float RowWidth, float& OutLeft, float& OutWidth) const;
	float GetFit(float RowWidth) const;
	int32 FindDotAt(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const;
	void SetHoveredDot(int32 Index);

	FPrismCarouselDotsLook Look;
	FPrismOnCarouselDotClicked OnDotClicked;
	int32 Count = 0;
	int32 HoveredDot = INDEX_NONE;
	float Position = 0.f;
	bool bWrap = false;
	TOptional<float> Progress;

	/** A box rounded to half its height: a circle when it is square. */
	FSlateRoundedBoxBrush RoundBrush = FSlateRoundedBoxBrush(FLinearColor::White);
};
