#include "Slate/SPrismCarouselParts.h"

#include "Rendering/DrawElements.h"
#include "Slate/SPrismCarouselPages.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismToggleMark.h"
#include "Styles/PrismLook.h"

namespace PrismCarouselPartsPrivate
{
	/** The chevron points down: a quarter turn makes it point sideways. */
	constexpr float QuarterTurn = UE_HALF_PI;

	/** A dot is easier to hit than it is large. */
	constexpr float MinRowHeight = 24.f;
}

//~ SPrismCarouselArrow

void SPrismCarouselArrow::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	OnClicked = InArgs._OnClicked;
	OnInteractionChanged = InArgs._OnInteractionChanged;
	ChildSlot
	[
		SAssignNew(Shape, SPrismShape).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SAssignNew(Head, SPrismToggleMark).Kind(EPrismIndicatorKind::Chevron)
		]
	];
	const float Turn = InArgs._PointsRight ? -PrismCarouselPartsPrivate::QuarterTurn : PrismCarouselPartsPrivate::QuarterTurn;
	Head->SetRenderTransform(FSlateRenderTransform(FQuat2D(Turn)));
	Head->SetRenderTransformPivot(FVector2D(0.5, 0.5));
}

EPrismWidgetState SPrismCarouselArrow::GetStates() const
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (!IsEnabled())
	{
		States |= EPrismWidgetState::Disabled;
	}
	if (IsHovered())
	{
		States |= EPrismWidgetState::Hovered;
	}
	if (bPressed)
	{
		States |= EPrismWidgetState::Pressed;
	}
	return States;
}

void SPrismCarouselArrow::SetLook(const FPrismInteractiveLook& Look, float Size, float HeadSize, const UPrismTheme* Theme, bool bAnimate)
{
	FPrismSizeConstraints Square;
	Square.bOverrideWidth = Square.bOverrideHeight = true;
	Square.Width = Square.Height = Size;
	Shape->SetSizeConstraints(Square);
	// The mark asks for no room of its own: what is left inside the padding is the size of the head.
	Shape->SetHAlign(HAlign_Fill);
	Shape->SetVAlign(VAlign_Fill);
	Shape->SetPadding(FMargin(FMath::Max((Size - HeadSize) * 0.5f, 0.f)));

	FPrismVisualState Target;
	Look.Resolve(GetStates(), Theme, Target);
	FPrismResolvedTransition Transition;
	if (bAnimate)
	{
		Look.Transition.Resolve(Theme, Transition);
	}
	Shape->TransitionTo(Target, Transition);
}

FReply SPrismCarouselArrow::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	bPressed = true;
	OnInteractionChanged.ExecuteIfBound();
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SPrismCarouselArrow::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return OnMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SPrismCarouselArrow::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bPressed || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	bPressed = false;
	OnInteractionChanged.ExecuteIfBound();
	if (MyGeometry.IsUnderLocation(MouseEvent.GetScreenSpacePosition()))
	{
		OnClicked.ExecuteIfBound();
	}
	return FReply::Handled().ReleaseMouseCapture();
}

void SPrismCarouselArrow::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	if (bPressed)
	{
		bPressed = false;
		OnInteractionChanged.ExecuteIfBound();
	}
}

void SPrismCarouselArrow::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismCarouselArrow::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

//~ SPrismCarouselDots

void SPrismCarouselDots::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	OnDotClicked = InArgs._OnDotClicked;
}

void SPrismCarouselDots::SetLook(const FPrismCarouselDotsLook& InLook)
{
	Look = InLook;
	Look.Size = FMath::Max(Look.Size, 0.f);
	Look.ActiveWidth = FMath::Max(Look.ActiveWidth, Look.Size);
	Look.Spacing = FMath::Max(Look.Spacing, 0.f);
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismCarouselDots::SetPosition(int32 InCount, float InPosition, bool bInWrap, const TOptional<float>& InProgress)
{
	if (Count == InCount && Position == InPosition && bWrap == bInWrap && Progress == InProgress)
	{
		return;
	}
	const bool bResized = Count != InCount;
	Count = InCount;
	Position = InPosition;
	bWrap = bInWrap;
	Progress = InProgress;
	Invalidate(bResized ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);
}

float SPrismCarouselDots::GetActivity(int32 Index) const
{
	return FMath::Max(0.f, 1.f - FMath::Abs(SPrismCarouselPages::GetOffset(Index, Position, Count, bWrap)));
}

FVector2D SPrismCarouselDots::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	// One page has no position to show.
	if (Count < 2 || Look.Size <= 0.f)
	{
		return FVector2D::ZeroVector;
	}
	return FVector2D((Count - 1) * (Look.Size + Look.Spacing) + Look.ActiveWidth, FMath::Max(Look.Size, PrismCarouselPartsPrivate::MinRowHeight));
}

float SPrismCarouselDots::GetFit(float RowWidth) const
{
	const float Wanted = (Count - 1) * (Look.Size + Look.Spacing) + Look.ActiveWidth;
	return Wanted > 0.f ? FMath::Min(1.f, RowWidth / Wanted) : 1.f;
}

void SPrismCarouselDots::GetDotSpan(int32 Index, float RowWidth, float& OutLeft, float& OutWidth) const
{
	const float Fit = GetFit(RowWidth);
	const float Wanted = ((Count - 1) * (Look.Size + Look.Spacing) + Look.ActiveWidth) * Fit;
	OutLeft = (RowWidth - Wanted) * 0.5f;
	for (int32 Before = 0; Before < Index; ++Before)
	{
		OutLeft += (FMath::Lerp(Look.Size, Look.ActiveWidth, GetActivity(Before)) + Look.Spacing) * Fit;
	}
	OutWidth = FMath::Lerp(Look.Size, Look.ActiveWidth, GetActivity(Index)) * Fit;
}

FVector2f SPrismCarouselDots::GetDotCenter(int32 Index, const FVector2f& RowSize) const
{
	float Left = 0.f;
	float Width = 0.f;
	GetDotSpan(Index, RowSize.X, Left, Width);
	return FVector2f(Left + Width * 0.5f, RowSize.Y * 0.5f);
}

int32 SPrismCarouselDots::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Row = AllottedGeometry.GetLocalSize();
	if (Count < 2 || Look.Size <= 0.f || Row.X <= 0.f || Row.Y <= 0.f)
	{
		return LayerId;
	}
	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	const float Height = Look.Size * GetFit(Row.X);
	const float Top = (Row.Y - Height) * 0.5f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		float Left = 0.f;
		float Width = 0.f;
		GetDotSpan(Index, Row.X, Left, Width);
		const float Activity = GetActivity(Index);
		const FLinearColor& Rest = Index == HoveredDot ? Look.HoveredColor : Look.Color;
		const FPaintGeometry Dot = AllottedGeometry.ToPaintGeometry(FVector2f(Width, Height), FSlateLayoutTransform(FVector2f(Left, Top)));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Dot, &RoundBrush, ESlateDrawEffect::None, FMath::Lerp(Rest, Look.ActiveColor, Progress.IsSet() ? 0.f : Activity) * Tint);

		if (Progress.IsSet() && Activity > 0.f && Progress.GetValue() > 0.f)
		{
			// The same dot in the active colour, cut off where the time is, so its round ends stay round.
			const FGeometry Passed = AllottedGeometry.MakeChild(FVector2f(Width * FMath::Min(Progress.GetValue(), 1.f), Height), FSlateLayoutTransform(FVector2f(Left, Top)));
			OutDrawElements.PushClip(FSlateClippingZone(Passed));
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 1, Dot, &RoundBrush, ESlateDrawEffect::None, Look.ActiveColor.CopyWithNewOpacity(Look.ActiveColor.A * Activity) * Tint);
			OutDrawElements.PopClip();
		}
	}
	return LayerId + 1;
}

int32 SPrismCarouselDots::FindDotAt(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const
{
	const float X = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()).X;
	const float Row = MyGeometry.GetLocalSize().X;
	const float Around = Look.Spacing * GetFit(Row) * 0.5f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		float Left = 0.f;
		float Width = 0.f;
		GetDotSpan(Index, Row, Left, Width);
		if (X >= Left - Around && X < Left + Width + Around)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void SPrismCarouselDots::SetHoveredDot(int32 Index)
{
	if (HoveredDot != Index)
	{
		HoveredDot = Index;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

FReply SPrismCarouselDots::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const int32 Dot = MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton ? FindDotAt(MyGeometry, MouseEvent) : INDEX_NONE;
	if (Dot == INDEX_NONE)
	{
		return FReply::Unhandled();
	}
	OnDotClicked.ExecuteIfBound(Dot);
	return FReply::Handled();
}

FReply SPrismCarouselDots::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return OnMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SPrismCarouselDots::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SetHoveredDot(FindDotAt(MyGeometry, MouseEvent));
	return FReply::Unhandled();
}

void SPrismCarouselDots::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	SetHoveredDot(INDEX_NONE);
}
