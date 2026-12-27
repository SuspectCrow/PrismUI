#include "Slate/SPrismTextBlock.h"

#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/PrismGradientRamp.h"

namespace PrismTextBox
{
	void MakeMapping(const FGeometry& PaintGeometry, FVector4f& OutBox, FVector4f& OutPerPixel)
	{
		// The material gets the pixel it draws at, in the space the geometry is painted in (Slate's vertex positions,
		// before a widget renderer's view offset, such as a Retainer Box's): the inverse of the widget's transform takes it back to the box.
		const FSlateRenderTransform ToLocal = PaintGeometry.GetAccumulatedRenderTransform().Inverse();
		const FVector2f Origin = ToLocal.TransformPoint(FVector2f::ZeroVector);
		const FVector2f StepX = ToLocal.TransformPoint(FVector2f(1.f, 0.f)) - Origin;
		const FVector2f StepY = ToLocal.TransformPoint(FVector2f(0.f, 1.f)) - Origin;
		const FVector2f Size = PaintGeometry.GetLocalSize();
		OutBox = FVector4f(Origin.X, Origin.Y, Size.X, Size.Y);
		OutPerPixel = FVector4f(StepX.X, StepX.Y, StepY.X, StepY.Y);
	}
}

void SPrismTextBlock::Construct(const FArguments& InArgs)
{
	STextBlock::Construct(STextBlock::FArguments()
		.SimpleTextMode(InArgs._SimpleTextMode)
		.OnAllFontFacesFinishLoading(InArgs._OnAllFontFacesFinishLoading));
}

void SPrismTextBlock::SetBoxMaterial(UMaterialInstanceDynamic* InMaterial)
{
	if (BoxMaterial.Get() != InMaterial)
	{
		BoxMaterial = InMaterial;
		bBoxApplied = false;
	}
}

int32 SPrismTextBlock::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	// Materials change on the game thread only; a loading screen paints on its own and keeps the last box.
	UMaterialInstanceDynamic* Material = BoxMaterial.Get();
	if (Material && IsInGameThread())
	{
		FVector4f Box;
		FVector4f PerPixel;
		PrismTextBox::MakeMapping(AllottedGeometry, Box, PerPixel);
		if (!bBoxApplied || Box != AppliedBox || PerPixel != AppliedPerPixel)
		{
			PrismGradientRamp::SetTextBox(*Material, Box, PerPixel);
			AppliedBox = Box;
			AppliedPerPixel = PerPixel;
			bBoxApplied = true;
		}
	}
	return STextBlock::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}
