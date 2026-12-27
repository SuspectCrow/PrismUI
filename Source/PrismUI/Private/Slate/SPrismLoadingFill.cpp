#include "Slate/SPrismLoadingFill.h"

#include "Layout/Geometry.h"
#include "Slate/SPrismShape.h"

namespace PrismLoadingFillPrivate
{
	/** Left to right, in the gradient's degrees (90 points right). */
	constexpr float FillAngle = 90.f;
}

void SPrismLoadingFill::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
}

void SPrismLoadingFill::SetProgress(float InProgress)
{
	InProgress = FMath::Clamp(InProgress, 0.f, 1.f);
	if (Progress != InProgress)
	{
		Progress = InProgress;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLoadingFill::SetColor(const TOptional<FLinearColor>& InColor)
{
	if (Color != InColor)
	{
		Color = InColor;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLoadingFill::SetOpacity(float InOpacity)
{
	InOpacity = FMath::Clamp(InOpacity, 0.f, 1.f);
	if (Opacity != InOpacity)
	{
		Opacity = InOpacity;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLoadingFill::SetShapeSource(const TSharedPtr<SPrismShape>& InShape)
{
	ShapeSource = InShape;
	Invalidate(EInvalidateWidgetReason::Paint);
}

int32 SPrismLoadingFill::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Progress <= 0.f || Opacity <= 0.f)
	{
		return LayerId;
	}

	FPrismShapeDesc Desc;
	if (const TSharedPtr<SPrismShape> Shape = ShapeSource.Pin())
	{
		const FPrismShapeDesc& Source = Shape->GetShape();
		Desc.CornerRadii = Source.CornerRadii;
		Desc.bCutCorners = Source.bCutCorners;
		Desc.CornerSmoothing = Source.CornerSmoothing;
	}
	if (Progress >= 1.f)
	{
		Desc.Fills.Add(FPrismPaint::MakeSolid(FLinearColor::White));
	}
	else
	{
		// Two pairs of stops at the same place: solid up to the progress, clear after it, with a hard edge between.
		FPrismPaint Fill;
		Fill.Type = EPrismFillType::LinearGradient;
		Fill.AngleDegrees = PrismLoadingFillPrivate::FillAngle;
		const FLinearColor Clear(1.f, 1.f, 1.f, 0.f);
		Fill.Stops.Add({ 0.f, FLinearColor::White });
		Fill.Stops.Add({ Progress, FLinearColor::White });
		Fill.Stops.Add({ Progress, Clear });
		Fill.Stops.Add({ 1.f, Clear });
		Desc.Fills.Add(MoveTemp(Fill));
	}
	Painter.SetShape(Desc);

	FLinearColor FillColor = Color.Get(InWidgetStyle.GetForegroundColor());
	FillColor.A *= Opacity;
	return Painter.Paint(OutDrawElements, LayerId, AllottedGeometry, FillColor * InWidgetStyle.GetColorAndOpacityTint(), ESlateDrawEffect::None);
}
