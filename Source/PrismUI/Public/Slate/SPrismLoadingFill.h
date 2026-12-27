#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismShapePainter.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class SPrismShape;

/**
 * The part of a loading or held button that fills from the left as the work or the hold progresses.
 *
 * It takes the corners of the shape it lies on (the button's background), so the fill is cut exactly at the rounded
 * edges, and the foreground colour it is given (the button's content colour) at its opacity, so it shows on every
 * button variant, unless it has a colour of its own. The mesh is rebuilt only when the progress or the corners change.
 */
class PRISMUI_API SPrismLoadingFill : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismLoadingFill)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** How much is done, 0..1. */
	void SetProgress(float InProgress);
	float GetProgress() const { return Progress; }

	/** A colour of its own instead of the foreground colour. Unset follows the foreground colour. */
	void SetColor(const TOptional<FLinearColor>& InColor);
	const TOptional<FLinearColor>& GetColor() const { return Color; }

	/** Share of the colour's strength the fill is drawn with. */
	void SetOpacity(float InOpacity);
	float GetOpacity() const { return Opacity; }

	/** The shape whose corners the fill takes. Without one the fill has square corners. */
	void SetShapeSource(const TSharedPtr<SPrismShape>& InShape);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

private:
	float Progress = 0.f;
	float Opacity = 0.25f;
	TOptional<FLinearColor> Color;
	TWeakPtr<SPrismShape> ShapeSource;

	/** A white shape with a hard edge at the progress; set while painting, as the corners can animate with states. */
	mutable FPrismShapePainter Painter;
};
