#include "Slate/SPrismShape.h"

#include "Rendering/SlateRenderTransform.h"

void SPrismShape::Construct(const FArguments& InArgs)
{
	Painter.SetShape(InArgs._Shape);
	Painter.SetPixelSnapping(InArgs._PixelSnapping);
	Current.Shape = InArgs._Shape;
	SizeConstraints = InArgs._SizeConstraints;

	ChildSlot
		.HAlign(InArgs._HAlign)
		.VAlign(InArgs._VAlign)
		.Padding(InArgs._Padding)
	[
		InArgs._Content.Widget
	];

	// Nothing here changes by itself: the widget repaints only when one of its setters asks for it, and a transition
	// uses an active timer that exists only while it runs.
	SetCanTick(false);
}

void SPrismShape::SetShape(const FPrismShapeDesc& InShape)
{
	StopTransition();
	if (Painter.SetShape(InShape))
	{
		Current.Shape = InShape;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismShape::SetVisualState(const FPrismVisualState& InState)
{
	StopTransition();
	ApplyVisualState(InState);
}

void SPrismShape::TransitionTo(const FPrismVisualState& InState, const FPrismResolvedTransition& InTransition)
{
	if (InTransition.IsInstant())
	{
		SetVisualState(InState);
		return;
	}
	if (GetTargetVisualState() == InState)
	{
		// Already there or already on the way: restarting would make the motion stutter.
		return;
	}

	Transition.Start(Current, InState, InTransition);
	if (!TransitionTimer.IsValid())
	{
		TransitionTimer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismShape::HandleTransitionTimer));
	}
}

void SPrismShape::AdvanceTransition(float DeltaTime)
{
	if (!Transition.IsActive())
	{
		return;
	}
	Transition.Advance(DeltaTime, Scratch);
	ApplyVisualState(Scratch);
}

EActiveTimerReturnType SPrismShape::HandleTransitionTimer(double CurrentTime, float DeltaTime)
{
	AdvanceTransition(DeltaTime);
	if (Transition.IsActive())
	{
		return EActiveTimerReturnType::Continue;
	}
	TransitionTimer.Reset();
	return EActiveTimerReturnType::Stop;
}

void SPrismShape::StopTransition()
{
	Transition.Stop();
	if (const TSharedPtr<FActiveTimerHandle> Timer = TransitionTimer.Pin())
	{
		UnRegisterActiveTimer(Timer.ToSharedRef());
	}
	TransitionTimer.Reset();
}

void SPrismShape::ApplyVisualState(const FPrismVisualState& InState)
{
	if (Painter.SetShape(InState.Shape))
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
	Current.Shape = InState.Shape;

	if (Current.bHasContentColor != InState.bHasContentColor || Current.ContentColor != InState.ContentColor)
	{
		Current.bHasContentColor = InState.bHasContentColor;
		Current.ContentColor = InState.ContentColor;
		// Text and icons that use the foreground colour pick this up while painting; nothing is pushed to them.
		SetForegroundColor(InState.bHasContentColor ? FSlateColor(InState.ContentColor) : FSlateColor::UseForeground());
	}

	if (Current.Scale != InState.Scale || Current.Translation != InState.Translation || Current.RotationDegrees != InState.RotationDegrees)
	{
		Current.Scale = InState.Scale;
		Current.Translation = InState.Translation;
		Current.RotationDegrees = InState.RotationDegrees;
		if (Current.HasTransform())
		{
			const FSlateRenderTransform RenderTransform = ::Concatenate(
				FScale2D(Current.Scale),
				FQuat2D(FMath::DegreesToRadians(Current.RotationDegrees)),
				FVector2D(Current.Translation));
			SetRenderTransformPivot(FVector2D(0.5, 0.5));
			SetRenderTransform(TOptional<FSlateRenderTransform>(RenderTransform));
		}
		else
		{
			SetRenderTransform(TOptional<FSlateRenderTransform>());
		}
	}
}

void SPrismShape::SetContent(const TSharedRef<SWidget>& InContent)
{
	ChildSlot.AttachWidget(InContent);
}

void SPrismShape::SetHAlign(EHorizontalAlignment InHAlign)
{
	ChildSlot.SetHorizontalAlignment(InHAlign);
}

void SPrismShape::SetVAlign(EVerticalAlignment InVAlign)
{
	ChildSlot.SetVerticalAlignment(InVAlign);
}

void SPrismShape::SetPadding(const FMargin& InPadding)
{
	ChildSlot.SetPadding(InPadding);
}

void SPrismShape::SetSizeConstraints(const FPrismSizeConstraints& InConstraints)
{
	if (SizeConstraints != InConstraints)
	{
		SizeConstraints = InConstraints;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismShape::SetPixelSnapping(bool bInPixelSnapping)
{
	if (Painter.GetPixelSnapping() != bInPixelSnapping)
	{
		Painter.SetPixelSnapping(bInPixelSnapping);
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

int32 SPrismShape::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// No disabled draw effect on purpose: Prism widgets express "disabled" through their state styles, and the
	// engine's effect on top of that would dim them twice.
	const int32 ShapeLayer = Painter.Paint(OutDrawElements, LayerId, AllottedGeometry, InWidgetStyle.GetColorAndOpacityTint(), ESlateDrawEffect::None);
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, ShapeLayer, InWidgetStyle, bParentEnabled);
}

FVector2D SPrismShape::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const FVector2D ContentSize = SCompoundWidget::ComputeDesiredSize(LayoutScaleMultiplier);
	return SizeConstraints.HasAny() ? SizeConstraints.Apply(ContentSize) : ContentSize;
}
