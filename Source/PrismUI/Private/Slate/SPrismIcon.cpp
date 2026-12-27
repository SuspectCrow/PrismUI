#include "Slate/SPrismIcon.h"

#include "Core/PrismIcons.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace PrismIconPrivate
{
	/** Squares along each side of the checkerboard. */
	constexpr int32 CheckerCells = 4;
	const FLinearColor CheckerLight = FLinearColor(FColor(150, 150, 150));
	const FLinearColor CheckerDark = FLinearColor(FColor(90, 90, 90));
}

void SPrismIcon::Construct(const FArguments& InArgs)
{
	Brush.DrawAs = ESlateBrushDrawType::Image;
	SetIcon(InArgs._Resource, InArgs._Size, InArgs._bMissing);
	SetTint(InArgs._Tint, InArgs._bUseContentColor);
}

void SPrismIcon::SetIcon(UObject* InResource, const FVector2f& InSize, bool bInMissing)
{
	if (Resource == InResource && Size == InSize && bMissing == bInMissing)
	{
		return;
	}
	const bool bSizeChanged = Size != InSize;
	Resource = InResource;
	Size = InSize;
	bMissing = bInMissing;
	Brush.SetResourceObject(bMissing ? nullptr : InResource);
	Brush.ImageSize = FVector2D(Size);
	Invalidate(bSizeChanged ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);
}

void SPrismIcon::SetTint(const FLinearColor& InTint, bool bInUseContentColor)
{
	if (Tint != InTint || bUseContentColor != bInUseContentColor)
	{
		Tint = InTint;
		bUseContentColor = bInUseContentColor;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

bool SPrismIcon::DrawsCheckerboard() const
{
	if (bMissing)
	{
		return true;
	}
	const UMaterialInterface* Material = Cast<UMaterialInterface>(Resource.Get());
	return Material && !PrismIcons::IsUIMaterial(*Material);
}

FVector2D SPrismIcon::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(Size);
}

int32 SPrismIcon::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	using namespace PrismIconPrivate;

	const ESlateDrawEffect Effect = ShouldBeEnabled(bParentEnabled) ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	// The widget's tint carries the opacity of what it sits in, so the icon fades with it.
	const FLinearColor WidgetTint = InWidgetStyle.GetColorAndOpacityTint();
	if (DrawsCheckerboard())
	{
		// One brush on one layer: Slate batches the squares into a single draw.
		const FSlateBrush* White = FCoreStyle::Get().GetBrush(TEXT("GenericWhiteBox"));
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), White, Effect, CheckerLight * WidgetTint);
		const FVector2f Cell = AllottedGeometry.GetLocalSize() / static_cast<float>(CheckerCells);
		for (int32 Y = 0; Y < CheckerCells; ++Y)
		{
			for (int32 X = (Y + 1) % 2; X < CheckerCells; X += 2)
			{
				FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(Cell, FSlateLayoutTransform(FVector2f(X * Cell.X, Y * Cell.Y))),
					White, Effect, CheckerDark * WidgetTint);
			}
		}
	}
	else if (Resource.IsValid())
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(), &Brush, Effect,
			GetDrawnTint(InWidgetStyle.GetForegroundColor()) * WidgetTint);
	}
	return LayerId;
}
