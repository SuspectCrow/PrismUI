#include "Slate/SPrismProgressBar.h"

#include "Layout/Geometry.h"

void SPrismProgressBar::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
}

void SPrismProgressBar::SetTrackShape(const FPrismShapeDesc& InShape)
{
	if (TrackPainter.SetShape(InShape))
	{
		Redraw();
	}
}

void SPrismProgressBar::SetFillShape(const FPrismShapeDesc& InShape)
{
	const bool bChanged = FillPainter.SetShape(InShape);
	FillCutPainter.SetShape(InShape);
	if (bChanged)
	{
		Redraw();
	}
}

void SPrismProgressBar::SetBufferShape(const FPrismShapeDesc& InShape)
{
	const bool bChanged = BufferPainter.SetShape(InShape);
	BufferCutPainter.SetShape(InShape);
	if (bChanged)
	{
		Redraw();
	}
}

void SPrismProgressBar::SetLayout(const FPrismProgressLayout& InLayout)
{
	if (!(Layout == InLayout))
	{
		Layout = InLayout;
		Ring.MarkDirty();
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismProgressBar::SetPercent(float InPercent, const FPrismResolvedTransition& InTransition)
{
	InPercent = FMath::Clamp(InPercent, 0.f, 1.f);
	if (InPercent == TargetPercent && (bValueAnimating || DisplayedPercent == TargetPercent))
	{
		return;
	}

	TargetPercent = InPercent;
	if (InTransition.IsInstant())
	{
		DisplayedPercent = TargetPercent;
		bValueAnimating = false;
	}
	else
	{
		// Start from what is shown now, so a value that changes mid-animation does not jump.
		StartPercent = DisplayedPercent;
		ValueTransition = InTransition;
		ValueElapsed = 0.f;
		bValueAnimating = true;
	}
	Redraw();
	UpdateTimer();
}

void SPrismProgressBar::SetBufferPercent(float InPercent)
{
	InPercent = FMath::Clamp(InPercent, 0.f, 1.f);
	if (BufferPercent != InPercent)
	{
		BufferPercent = InPercent;
		Redraw();
	}
}

void SPrismProgressBar::SetIndeterminate(bool bInIndeterminate)
{
	if (bIndeterminate != bInIndeterminate)
	{
		bIndeterminate = bInIndeterminate;
		MarqueePhase = 0.f;
		Redraw();
		UpdateTimer();
	}
}

void SPrismProgressBar::AdvanceTime(float DeltaTime)
{
	DeltaTime = FMath::Max(DeltaTime, 0.f);

	if (bValueAnimating)
	{
		ValueElapsed += DeltaTime;
		if (ValueTransition.IsFinished(ValueElapsed))
		{
			DisplayedPercent = TargetPercent;
			bValueAnimating = false;
		}
		else
		{
			DisplayedPercent = FMath::Clamp(FMath::Lerp(StartPercent, TargetPercent, ValueTransition.Evaluate(ValueElapsed)), 0.f, 1.f);
		}
		Redraw();
	}

	if (bIndeterminate)
	{
		// One trip takes MarqueeDuration; the phase runs 0..2 for there and back.
		MarqueePhase = FMath::Fmod(MarqueePhase + DeltaTime / FMath::Max(Layout.MarqueeDuration, 0.05f), 2.f);
		Redraw();
	}
}

void SPrismProgressBar::Redraw()
{
	Ring.MarkDirty();
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismProgressBar::UpdateTimer()
{
	if (IsAnimating() && !Timer.IsValid())
	{
		Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismProgressBar::HandleTimer));
	}
}

EActiveTimerReturnType SPrismProgressBar::HandleTimer(double CurrentTime, float DeltaTime)
{
	AdvanceTime(DeltaTime);
	if (IsAnimating())
	{
		return EActiveTimerReturnType::Continue;
	}
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}

int32 SPrismProgressBar::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Layout.Shape == EPrismProgressShape::Ring)
	{
		const FPrismProgressRing::FContent Content{ Layout, TrackPainter.GetShape(), FillPainter.GetShape(), BufferPainter.GetShape(), DisplayedPercent, BufferPercent, bIndeterminate, MarqueePhase };
		Ring.Paint(Content, AllottedGeometry, OutDrawElements, LayerId, InWidgetStyle.GetColorAndOpacityTint());
		return LayerId;
	}

	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const bool bVertical = Layout.IsVertical();

	// The bar keeps its thickness and sits in the middle of whatever room it was given across its axis.
	const float AvailableCross = bVertical ? LocalSize.X : LocalSize.Y;
	const float Thickness = Layout.Thickness > 0.f ? FMath::Min(Layout.Thickness, AvailableCross) : AvailableCross;
	const float CrossOffset = (AvailableCross - Thickness) * 0.5f;
	const FVector2f BarSize = bVertical ? FVector2f(Thickness, LocalSize.Y) : FVector2f(LocalSize.X, Thickness);
	const FVector2f BarOffset = bVertical ? FVector2f(CrossOffset, 0.f) : FVector2f(0.f, CrossOffset);
	if (BarSize.X <= 0.f || BarSize.Y <= 0.f)
	{
		return LayerId;
	}

	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	TArray<FPrismProgressPiece, TInlineAllocator<16>> Pieces;

	const auto PaintRange = [&](const FPrismShapePainter& FullPainter, const FPrismShapePainter& CutPainter, float From, float To, const FMargin& Padding, int32 Layer)
	{
		int32 MaxLayer = Layer;
		PrismBarGeometry::ComputePieces(Layout, BarSize, From, To, Padding, Pieces);
		for (const FPrismProgressPiece& Piece : Pieces)
		{
			const FGeometry PieceGeometry = AllottedGeometry.MakeChild(Piece.Size, FSlateLayoutTransform(BarOffset + Piece.Position));
			const FPrismShapePainter& Painter = Piece.bFull ? FullPainter : CutPainter;
			MaxLayer = FMath::Max(MaxLayer, Painter.Paint(OutDrawElements, Layer, PieceGeometry, Tint, ESlateDrawEffect::None));
		}
		return MaxLayer;
	};

	int32 Layer = PaintRange(TrackPainter, TrackPainter, 0.f, 1.f, FMargin(0.f), LayerId);

	if (bIndeterminate)
	{
		const float Fraction = FMath::Clamp(Layout.MarqueeFraction, 0.05f, 1.f);
		const float Trip = MarqueePhase <= 1.f ? MarqueePhase : 2.f - MarqueePhase;
		// Slows down at both ends, so the turn does not look like a bounce off a wall.
		const float Eased = Trip * Trip * (3.f - 2.f * Trip);
		const float From = Eased * (1.f - Fraction);
		Layer = PaintRange(FillPainter, FillCutPainter, From, From + Fraction, Layout.FillPadding, Layer + 1);
	}
	else
	{
		if (BufferPercent > DisplayedPercent)
		{
			Layer = PaintRange(BufferPainter, BufferCutPainter, 0.f, BufferPercent, Layout.FillPadding, Layer + 1);
		}
		Layer = PaintRange(FillPainter, FillCutPainter, 0.f, DisplayedPercent, Layout.FillPadding, Layer + 1);
	}
	return Layer;
}

FVector2D SPrismProgressBar::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const double Thickness = FMath::Max(Layout.Thickness, 0.f);
	const double Length = FMath::Max(Layout.Length, 0.f);
	if (Layout.Shape == EPrismProgressShape::Ring)
	{
		return FVector2D(Length, Length);
	}
	return Layout.IsVertical() ? FVector2D(Thickness, Length) : FVector2D(Length, Thickness);
}
