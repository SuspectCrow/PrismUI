#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

/**
 * A row of dots, one per option, with the selected one in another colour. All dots are one batch: they are drawn with
 * the same brush. When the row is given less width than it asks for, dots and gaps shrink together.
 */
class PRISMUI_API SPrismStepperPips : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismStepperPips)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** How many dots, and which one is the selected one (-1 for none). */
	void SetPosition(int32 InCount, int32 InSelected);
	int32 GetCount() const { return Count; }
	int32 GetSelected() const { return Selected; }

	void SetLook(float InPipSize, float InSpacing, const FLinearColor& InColor, const FLinearColor& InSelectedColor);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	int32 Count = 0;
	int32 Selected = INDEX_NONE;
	float PipSize = 4.f;
	float Spacing = 4.f;
	FLinearColor Color = FLinearColor::White;
	FLinearColor SelectedColor = FLinearColor::White;

	/** A box rounded to half its height: a circle. */
	FSlateRoundedBoxBrush RoundBrush = FSlateRoundedBoxBrush(FLinearColor::White);
};
