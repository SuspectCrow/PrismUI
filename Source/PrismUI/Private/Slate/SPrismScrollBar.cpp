#include "Slate/SPrismScrollBar.h"

#include "Brushes/SlateNoResource.h"
#include "Layout/Geometry.h"
#include "Styling/SlateTypes.h"
#include "Widgets/Layout/SScrollBarTrack.h"

namespace PrismScrollBarPrivate
{
	/**
	 * The engine's bar draws nothing with this style. Its pieces still lay out and take part in hit testing, which its
	 * dragging relies on: it asks whether its own thumb is under the pointer.
	 */
	const FScrollBarStyle& GetEmptyStyle()
	{
		static const FScrollBarStyle Style = []()
		{
			const FSlateNoResource None;
			return FScrollBarStyle()
				.SetHorizontalBackgroundImage(None)
				.SetVerticalBackgroundImage(None)
				.SetHorizontalTopSlotImage(None)
				.SetVerticalTopSlotImage(None)
				.SetHorizontalBottomSlotImage(None)
				.SetVerticalBottomSlotImage(None)
				.SetNormalThumbImage(None)
				.SetHoveredThumbImage(None)
				.SetDraggedThumbImage(None);
		}();
		return Style;
	}

	/** Padding along the bar belongs to the engine's track (so its thumb lands where ours is drawn); across, to us. */
	FMargin AlongPadding(const FMargin& Padding, EOrientation Orientation)
	{
		return Orientation == Orient_Vertical ? FMargin(0.f, Padding.Top, 0.f, Padding.Bottom) : FMargin(Padding.Left, 0.f, Padding.Right, 0.f);
	}
}

float FPrismScrollBarLayout::GetCrossSize(EOrientation Orientation) const
{
	const float CrossPadding = Orientation == Orient_Vertical ? Padding.Left + Padding.Right : Padding.Top + Padding.Bottom;
	return FMath::Max(Thickness, HoverThickness) + CrossPadding;
}

void SPrismScrollBar::FTween::Snap(float InValue)
{
	Value = From = To = InValue;
	bActive = false;
}

void SPrismScrollBar::FTween::Retarget(float InTo, const FPrismResolvedTransition& InTransition)
{
	if (InTo == To)
	{
		return;
	}
	if (InTransition.IsInstant())
	{
		Snap(InTo);
		return;
	}
	From = Value;
	To = InTo;
	Elapsed = 0.f;
	Transition = InTransition;
	bActive = true;
}

void SPrismScrollBar::FTween::Advance(float DeltaTime)
{
	if (!bActive)
	{
		return;
	}
	Elapsed += DeltaTime;
	Value = FMath::Lerp(From, To, Transition.Evaluate(Elapsed));
	if (Transition.IsFinished(Elapsed))
	{
		Snap(To);
	}
}

void SPrismScrollBar::Construct(const FArguments& InArgs)
{
	OnInteractionChanged = InArgs._OnInteractionChanged;
	OnStateChanged = InArgs._OnStateChanged;

	const float Cross = Layout.GetCrossSize(InArgs._Orientation);
	SScrollBar::Construct(SScrollBar::FArguments()
		.Orientation(InArgs._Orientation)
		.Style(&PrismScrollBarPrivate::GetEmptyStyle())
		.Thickness(FVector2D(Cross, Cross))
		.Padding(PrismScrollBarPrivate::AlongPadding(Layout.Padding, InArgs._Orientation)));

	Opacity.Snap(1.f);
	CurrentThickness.Snap(Layout.Thickness);
}

void SPrismScrollBar::SetLayout(const FPrismScrollBarLayout& InLayout)
{
	Layout = InLayout;
	const float Cross = Layout.GetCrossSize(Orientation);
	SetThickness(FVector2D(Cross, Cross));
	SetPadding(PrismScrollBarPrivate::AlongPadding(Layout.Padding, Orientation));

	// Always keeps the bar even with nothing to scroll; the other two let the engine collapse it then.
	SetScrollBarAlwaysVisible(Layout.Visibility == EPrismScrollBarVisibility::Always);
	SetScrollBarTrackAlwaysVisible(false);
	SetUserVisibility(EVisibility::Visible);

	CurrentThickness.Snap(GetTargetThickness());
	if (Layout.Visibility == EPrismScrollBarVisibility::AutoHide)
	{
		Reveal();
	}
	else
	{
		Opacity.Snap(1.f);
	}
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismScrollBar::SetTrackShape(const FPrismShapeDesc& InShape)
{
	if (TrackPainter.SetShape(InShape))
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismScrollBar::SetThumbState(const FPrismVisualState& InState, const FPrismResolvedTransition& InTransition)
{
	const FPrismVisualState& Target = ThumbTransition.IsActive() ? ThumbTransition.GetTarget() : ThumbCurrent;
	if (InTransition.IsInstant())
	{
		ThumbTransition.Stop();
		ThumbCurrent = InState;
		ThumbPainter.SetShape(ThumbCurrent.Shape);
		Invalidate(EInvalidateWidgetReason::Paint);
		return;
	}
	if (Target == InState)
	{
		return;
	}
	ThumbTransition.Start(ThumbCurrent, InState, InTransition);
	EnsureTimer();
}

bool SPrismScrollBar::IsInteracting() const
{
	return bDraggingThumb || IsHovered();
}

float SPrismScrollBar::GetTargetThickness() const
{
	const float Hover = Layout.HoverThickness > 0.f ? Layout.HoverThickness : Layout.Thickness;
	return IsInteracting() ? Hover : Layout.Thickness;
}

bool SPrismScrollBar::IsAnimating() const
{
	const bool bWaitingToFade = Layout.Visibility == EPrismScrollBarVisibility::AutoHide && !IsInteracting() && Opacity.To > 0.f;
	return ThumbTransition.IsActive() || Opacity.bActive || CurrentThickness.bActive || bWaitingToFade;
}

void SPrismScrollBar::Advance(float DeltaTime)
{
	if (ThumbTransition.IsActive())
	{
		ThumbTransition.Advance(DeltaTime, ThumbScratch);
		ThumbCurrent = ThumbScratch;
		ThumbPainter.SetShape(ThumbCurrent.Shape);
	}

	if (Layout.Visibility == EPrismScrollBarVisibility::AutoHide && !IsInteracting())
	{
		IdleTime += DeltaTime;
		if (IdleTime >= Layout.AutoHideDelay)
		{
			Opacity.Retarget(0.f, Layout.Transition);
		}
	}
	Opacity.Advance(DeltaTime);
	CurrentThickness.Advance(DeltaTime);
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismScrollBar::Reveal()
{
	IdleTime = 0.f;
	Opacity.Retarget(1.f, Layout.Transition);
	EnsureTimer();
}

void SPrismScrollBar::EnsureTimer()
{
	if (!Timer.IsValid() && IsAnimating())
	{
		Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismScrollBar::HandleTimer));
	}
}

EActiveTimerReturnType SPrismScrollBar::HandleTimer(double CurrentTime, float DeltaTime)
{
	Advance(DeltaTime);
	if (IsAnimating())
	{
		return EActiveTimerReturnType::Continue;
	}
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}

void SPrismScrollBar::HandleInteractionChanged()
{
	CurrentThickness.Retarget(GetTargetThickness(), Layout.Transition);
	if (Layout.Visibility == EPrismScrollBarVisibility::AutoHide)
	{
		// Under the pointer it stays; once the pointer leaves, the wait starts over.
		Reveal();
	}
	EnsureTimer();
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismScrollBar::SetState(float InOffsetFraction, float InThumbSizeFraction, bool bCallOnUserScrolled)
{
	const float PreviousOffset = DistanceFromTop();
	const float PreviousSize = ThumbSizeFraction();
	SScrollBar::SetState(InOffsetFraction, InThumbSizeFraction, bCallOnUserScrolled);
	if (PreviousOffset == DistanceFromTop() && PreviousSize == ThumbSizeFraction())
	{
		return;
	}
	// Only a real scroll wakes an auto-hidden bar: a new layout of the same content keeps it hidden.
	if (Layout.Visibility == EPrismScrollBarVisibility::AutoHide && PreviousOffset != DistanceFromTop())
	{
		Reveal();
	}
	Invalidate(EInvalidateWidgetReason::Paint);
	OnStateChanged.ExecuteIfBound();
}

FReply SPrismScrollBar::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const bool bWasDragging = bDraggingThumb;
	const FReply Reply = SScrollBar::OnMouseButtonDown(MyGeometry, MouseEvent);
	if (bWasDragging != bDraggingThumb)
	{
		HandleInteractionChanged();
	}
	return Reply;
}

FReply SPrismScrollBar::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const bool bWasDragging = bDraggingThumb;
	const FReply Reply = SScrollBar::OnMouseButtonUp(MyGeometry, MouseEvent);
	if (bWasDragging != bDraggingThumb)
	{
		HandleInteractionChanged();
	}
	return Reply;
}

void SPrismScrollBar::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	SScrollBar::OnMouseCaptureLost(CaptureLostEvent);
	// The engine's bar keeps believing it drags when capture is taken away (another window, a focus change).
	if (bDraggingThumb)
	{
		bDraggingThumb = false;
		HandleInteractionChanged();
	}
}

void SPrismScrollBar::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SScrollBar::OnMouseEnter(MyGeometry, MouseEvent);
	HandleInteractionChanged();
}

void SPrismScrollBar::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SScrollBar::OnMouseLeave(MouseEvent);
	HandleInteractionChanged();
}

void SPrismScrollBar::ComputeRects(const FPrismScrollBarLayout& InLayout, EOrientation InOrientation, FVector2f BarSize, float InThickness, float MinThumbSize,
	float OffsetFraction, float ThumbSizeFraction, FSlateRect& OutTrack, FSlateRect& OutThumb)
{
	const bool bVertical = InOrientation == Orient_Vertical;
	const FMargin& Padding = InLayout.Padding;

	// Along the bar: the engine's track, inside the padding.
	const float AlongStart = bVertical ? Padding.Top : Padding.Left;
	const float AlongEnd = (bVertical ? BarSize.Y - Padding.Bottom : BarSize.X - Padding.Right);
	const float TrackLength = FMath::Max(AlongEnd - AlongStart, 0.f);

	// Across: the thickness, held against the outer edge (right, or bottom), so growing reaches into the content
	// side and the edge of the screen stays put.
	const float CrossStart = bVertical ? Padding.Left : Padding.Top;
	const float CrossEnd = bVertical ? BarSize.X - Padding.Right : BarSize.Y - Padding.Bottom;
	const float Thickness = FMath::Clamp(InThickness, 0.f, FMath::Max(CrossEnd - CrossStart, 0.f));
	const float Cross = CrossEnd - Thickness;

	auto MakeRect = [bVertical, Cross, Thickness](float Start, float Length)
	{
		return bVertical ? FSlateRect(Cross, Start, Cross + Thickness, Start + Length) : FSlateRect(Start, Cross, Start + Length, Cross + Thickness);
	};
	OutTrack = MakeRect(AlongStart, TrackLength);

	if (ThumbSizeFraction >= 1.f - KINDA_SMALL_NUMBER)
	{
		OutThumb = FSlateRect(0.f, 0.f, 0.f, 0.f);
		return;
	}
	// The same arithmetic as SScrollBarTrack::FTrackSizeInfo.
	const float BiasedTrackSize = TrackLength - MinThumbSize;
	const float ThumbStart = BiasedTrackSize * OffsetFraction;
	const float ThumbLength = MinThumbSize + ThumbSizeFraction * BiasedTrackSize;
	OutThumb = MakeRect(AlongStart + ThumbStart, ThumbLength);
}

int32 SPrismScrollBar::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// The engine's pieces draw nothing, but they must be painted to be hit-tested.
	const int32 ChildLayer = SScrollBar::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 1, InWidgetStyle, bParentEnabled);

	FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	Tint.A *= Opacity.Value;
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	if (Tint.A <= 0.f || Size.X <= 0.f || Size.Y <= 0.f)
	{
		return ChildLayer;
	}

	FSlateRect TrackRect;
	FSlateRect ThumbRect;
	ComputeRects(Layout, Orientation, Size, CurrentThickness.Value, Track->GetMinThumbSize(), DistanceFromTop(), ThumbSizeFraction(), TrackRect, ThumbRect);

	auto MakeGeometry = [&AllottedGeometry](const FSlateRect& Rect)
	{
		return AllottedGeometry.MakeChild(FVector2f(Rect.GetSize()), FSlateLayoutTransform(FVector2f(Rect.GetTopLeft())));
	};
	if (TrackRect.GetArea() > 0.f)
	{
		TrackPainter.Paint(OutDrawElements, LayerId, MakeGeometry(TrackRect), Tint, ESlateDrawEffect::None);
	}
	int32 Layer = ChildLayer;
	if (ThumbRect.GetArea() > 0.f)
	{
		Layer = ThumbPainter.Paint(OutDrawElements, ChildLayer + 1, MakeGeometry(ThumbRect), Tint, ESlateDrawEffect::None);
	}
	return Layer;
}
