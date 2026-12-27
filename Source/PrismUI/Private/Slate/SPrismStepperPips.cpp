#include "Slate/SPrismStepperPips.h"

#include "Rendering/DrawElements.h"

void SPrismStepperPips::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
}

void SPrismStepperPips::SetPosition(int32 InCount, int32 InSelected)
{
	if (Count != InCount)
	{
		Count = InCount;
		Selected = InSelected;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
	else if (Selected != InSelected)
	{
		Selected = InSelected;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismStepperPips::SetLook(float InPipSize, float InSpacing, const FLinearColor& InColor, const FLinearColor& InSelectedColor)
{
	PipSize = FMath::Max(InPipSize, 0.f);
	Spacing = FMath::Max(InSpacing, 0.f);
	Color = InColor;
	SelectedColor = InSelectedColor;
	Invalidate(EInvalidateWidgetReason::Layout);
}

FVector2D SPrismStepperPips::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	// One option has no position to show.
	if (Count < 2 || PipSize <= 0.f)
	{
		return FVector2D::ZeroVector;
	}
	return FVector2D(Count * PipSize + (Count - 1) * Spacing, PipSize);
}

int32 SPrismStepperPips::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	const FVector2f Wanted(GetDesiredSize());
	if (Wanted.X <= 0.f || Size.X <= 0.f || Size.Y <= 0.f)
	{
		return LayerId;
	}

	const float Fit = FMath::Min(1.f, Size.X / Wanted.X);
	const float Diameter = PipSize * Fit;
	const float Step = (PipSize + Spacing) * Fit;
	const FVector2f First((Size.X - Wanted.X * Fit) * 0.5f, (Size.Y - Diameter) * 0.5f);
	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FPaintGeometry Dot = AllottedGeometry.ToPaintGeometry(FVector2f(Diameter, Diameter), FSlateLayoutTransform(FVector2f(First.X + Index * Step, First.Y)));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Dot, &RoundBrush, ESlateDrawEffect::None, (Index == Selected ? SelectedColor : Color) * Tint);
	}
	return LayerId;
}
