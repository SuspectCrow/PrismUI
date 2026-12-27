#include "Slate/SPrismSlider.h"

#include "Framework/Application/SlateApplication.h"
#include "Layout/Geometry.h"

void SPrismSlider::Construct(const FArguments& InArgs)
{
	OnValueChanged = InArgs._OnValueChanged;
	OnDragStarted = InArgs._OnDragStarted;
	OnDragEnded = InArgs._OnDragEnded;
	OnInteractionChanged = InArgs._OnInteractionChanged;
	IsAcceptPress = InArgs._IsAcceptPress;
	OnOwnerKeyDown = InArgs._OnOwnerKeyDown;
	SetCanTick(false);
}

void SPrismSlider::SetLayout(const FPrismSliderLayout& InLayout)
{
	if (!(Layout == InLayout))
	{
		Layout = InLayout;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismSlider::SetTrackShape(const FPrismShapeDesc& InShape)
{
	if (TrackPainter.SetShape(InShape))
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismSlider::SetFillShape(const FPrismShapeDesc& InShape)
{
	if (FillPainter.SetShape(InShape))
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismSlider::SetThumbState(const FPrismVisualState& InState, const FPrismResolvedTransition& InTransition)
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
	if (!ThumbTimer.IsValid())
	{
		ThumbTimer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismSlider::HandleThumbTimer));
	}
}

void SPrismSlider::AdvanceThumbTransition(float DeltaTime)
{
	if (!ThumbTransition.IsActive())
	{
		return;
	}
	ThumbTransition.Advance(DeltaTime, ThumbScratch);
	ThumbCurrent = ThumbScratch;
	ThumbPainter.SetShape(ThumbCurrent.Shape);
	Invalidate(EInvalidateWidgetReason::Paint);
}

EActiveTimerReturnType SPrismSlider::HandleThumbTimer(double CurrentTime, float DeltaTime)
{
	AdvanceThumbTransition(DeltaTime);
	if (ThumbTransition.IsActive())
	{
		return EActiveTimerReturnType::Continue;
	}
	ThumbTimer.Reset();
	return EActiveTimerReturnType::Stop;
}

float SPrismSlider::Snap(float InValue, float InStep)
{
	InValue = FMath::Clamp(InValue, 0.f, 1.f);
	if (InStep > 0.f)
	{
		// The last step may be shorter than the others, so the end of the range stays reachable.
		InValue = FMath::Min(FMath::RoundToFloat(InValue / InStep) * InStep, 1.f);
	}
	return InValue;
}

void SPrismSlider::SetValue(float InValue)
{
	InValue = Snap(InValue, Step);
	if (Value != InValue)
	{
		Value = InValue;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismSlider::SetStep(float InStep)
{
	Step = FMath::Clamp(InStep, 0.f, 1.f);
	SetValue(Value);
}

void SPrismSlider::CommitUserValue(float InValue)
{
	const float Previous = Value;
	SetValue(InValue);
	if (Value != Previous)
	{
		OnValueChanged.ExecuteIfBound(Value);
	}
}

bool SPrismSlider::StepBy(int32 Steps)
{
	const float Previous = Value;
	const float Increment = Step > 0.f ? Step : KeyStep;
	float Next = Value + Increment * static_cast<float>(Steps);
	if (Step <= 0.f && Notch.IsSet() && (Previous - *Notch) * (Next - *Notch) < 0.f)
	{
		Next = *Notch;
	}
	CommitUserValue(Next);
	return Value != Previous;
}

float SPrismSlider::ValueFromPosition(const FPrismSliderLayout& Layout, FVector2f SliderSize, FVector2f LocalPosition)
{
	const bool bVertical = Layout.Orientation == Orient_Vertical;
	const float Length = bVertical ? SliderSize.Y : SliderSize.X;
	const float Thumb = bVertical ? Layout.ThumbSize.Y : Layout.ThumbSize.X;
	const float Travel = Length - Thumb;
	if (Travel <= 0.f)
	{
		return 0.f;
	}
	// The thumb's centre follows the pointer, so half a thumb at each end is not part of the range.
	const float Along = (bVertical ? LocalPosition.Y : LocalPosition.X) - Thumb * 0.5f;
	const float Alpha = FMath::Clamp(Along / Travel, 0.f, 1.f);
	// A vertical slider grows upwards.
	return bVertical ? 1.f - Alpha : Alpha;
}

float SPrismSlider::CatchNotch(const FPrismSliderLayout& Layout, FVector2f SliderSize, float InValue, float InNotch)
{
	return FVector2f::Distance(ThumbCenterFromValue(Layout, SliderSize, InValue), ThumbCenterFromValue(Layout, SliderSize, InNotch)) <= NotchReach ? InNotch : InValue;
}

float SPrismSlider::ValueUnderPointer(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const
{
	const FVector2f Size = MyGeometry.GetLocalSize();
	const float Pointed = ValueFromPosition(Layout, Size, MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()));
	return Step <= 0.f && Notch.IsSet() ? CatchNotch(Layout, Size, Pointed, *Notch) : Pointed;
}

FVector2f SPrismSlider::ThumbCenterFromValue(const FPrismSliderLayout& Layout, FVector2f SliderSize, float InValue)
{
	InValue = FMath::Clamp(InValue, 0.f, 1.f);
	if (Layout.Orientation == Orient_Vertical)
	{
		const float Travel = FMath::Max(SliderSize.Y - Layout.ThumbSize.Y, 0.f);
		return FVector2f(SliderSize.X * 0.5f, Layout.ThumbSize.Y * 0.5f + (1.f - InValue) * Travel);
	}
	const float Travel = FMath::Max(SliderSize.X - Layout.ThumbSize.X, 0.f);
	return FVector2f(Layout.ThumbSize.X * 0.5f + InValue * Travel, SliderSize.Y * 0.5f);
}

int32 SPrismSlider::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	if (Size.X <= 0.f || Size.Y <= 0.f)
	{
		return LayerId;
	}
	const bool bVertical = Layout.Orientation == Orient_Vertical;
	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	const FVector2f Center = ThumbCenterFromValue(Layout, Size, Value);

	// The track runs the whole length; the fill runs from the start of the range to the thumb's centre.
	const float Thickness = FMath::Min(Layout.TrackThickness, bVertical ? Size.X : Size.Y);
	FVector2f TrackPosition;
	FVector2f TrackSize;
	FVector2f FillPosition;
	FVector2f FillSize;
	if (bVertical)
	{
		TrackPosition = FVector2f((Size.X - Thickness) * 0.5f, 0.f);
		TrackSize = FVector2f(Thickness, Size.Y);
		FillPosition = FVector2f(TrackPosition.X, Center.Y);
		FillSize = FVector2f(Thickness, Size.Y - Center.Y);
	}
	else
	{
		TrackPosition = FVector2f(0.f, (Size.Y - Thickness) * 0.5f);
		TrackSize = FVector2f(Size.X, Thickness);
		FillPosition = TrackPosition;
		FillSize = FVector2f(Center.X, Thickness);
	}

	int32 Layer = LayerId;
	if (Thickness > 0.f)
	{
		Layer = TrackPainter.Paint(OutDrawElements, Layer, AllottedGeometry.MakeChild(TrackSize, FSlateLayoutTransform(TrackPosition)), Tint, ESlateDrawEffect::None);
		if (FillSize.X > 0.f && FillSize.Y > 0.f)
		{
			Layer = FillPainter.Paint(OutDrawElements, Layer + 1, AllottedGeometry.MakeChild(FillSize, FSlateLayoutTransform(FillPosition)), Tint, ESlateDrawEffect::None);
		}
	}

	// The thumb's look may scale or shift it: it grows around its centre, so the value it points at does not move.
	const FVector2f ThumbSize = Layout.ThumbSize * FMath::Max(ThumbCurrent.Scale, 0.f);
	if (ThumbSize.X > 0.f && ThumbSize.Y > 0.f)
	{
		const FVector2f ThumbPosition = Center - ThumbSize * 0.5f + ThumbCurrent.Translation;
		Layer = ThumbPainter.Paint(OutDrawElements, Layer + 1, AllottedGeometry.MakeChild(ThumbSize, FSlateLayoutTransform(ThumbPosition)), Tint, ESlateDrawEffect::None);
	}
	return Layer;
}

FVector2D SPrismSlider::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const double Length = FMath::Max(Layout.Length, 0.f);
	if (Layout.Orientation == Orient_Vertical)
	{
		return FVector2D(FMath::Max(Layout.ThumbSize.X, Layout.TrackThickness), Length);
	}
	return FVector2D(Length, FMath::Max(Layout.ThumbSize.Y, Layout.TrackThickness));
}

FReply SPrismSlider::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	if (IsAcceptPress.IsBound() && IsAcceptPress.Execute())
	{
		// Taken, so nothing behind the slider reacts, and the focus stays where it is.
		ToggleValueKeys();
		return FReply::Handled();
	}
	bDragging = true;
	OnDragStarted.ExecuteIfBound();
	// A press anywhere on the track brings the thumb there, and the drag continues from that spot.
	CommitUserValue(ValueUnderPointer(MyGeometry, MouseEvent));
	OnInteractionChanged.ExecuteIfBound();
	return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared(), EFocusCause::Mouse);
}

FReply SPrismSlider::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bDragging && HasMouseCapture())
	{
		CommitUserValue(ValueUnderPointer(MyGeometry, MouseEvent));
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SPrismSlider::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bDragging && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		EndDrag();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

void SPrismSlider::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	EndDrag();
}

void SPrismSlider::EndDrag()
{
	if (bDragging)
	{
		bDragging = false;
		OnDragEnded.ExecuteIfBound();
		OnInteractionChanged.ExecuteIfBound();
	}
}

void SPrismSlider::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismSlider::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SLeafWidget::OnMouseLeave(MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

FReply SPrismSlider::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (OnOwnerKeyDown.IsBound() && OnOwnerKeyDown.Execute(InKeyEvent))
	{
		return FReply::Handled();
	}
	const EUINavigationAction Action = FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent);
	if (Action == EUINavigationAction::Accept)
	{
		ToggleValueKeys();
		return FReply::Handled();
	}
	// Back ends setting the value. With the value keys already off it is left to the screen, which closes on it.
	if (Action == EUINavigationAction::Back && bValueKeysActive && bBackEndsAdjusting)
	{
		ToggleValueKeys();
		return FReply::Handled();
	}
	if (!bValueKeysActive)
	{
		// Every direction is left to navigation, so the slider can be passed in a row of widgets.
		return SLeafWidget::OnKeyDown(MyGeometry, InKeyEvent);
	}

	// Asking for the navigation direction covers arrow keys, the D-pad and the stick with one check, and follows
	// whatever the project's navigation config maps to them.
	const EUINavigation Direction = FSlateApplication::Get().GetNavigationDirectionFromKey(InKeyEvent);
	const bool bVertical = Layout.Orientation == Orient_Vertical;

	int32 Steps = 0;
	if (bVertical)
	{
		Steps = Direction == EUINavigation::Up ? 1 : Direction == EUINavigation::Down ? -1 : 0;
	}
	else
	{
		Steps = Direction == EUINavigation::Right ? 1 : Direction == EUINavigation::Left ? -1 : 0;
	}
	if (Steps != 0)
	{
		// Handled even at the end of the range: holding the key should not suddenly jump to a neighbour.
		StepBy(Steps);
		return FReply::Handled();
	}
	return SLeafWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SPrismSlider::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	// Arriving at a slider is arriving to set it.
	bValueKeysActive = true;
	OnInteractionChanged.ExecuteIfBound();
	return SLeafWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

void SPrismSlider::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	SLeafWidget::OnFocusLost(InFocusEvent);
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismSlider::ToggleValueKeys()
{
	bValueKeysActive = !bValueKeysActive;
	OnInteractionChanged.ExecuteIfBound();
}
