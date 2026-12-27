#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/** The header of a marked category: Prism's triangle and the name, over a purple tint across the whole row. */
class SPrismCategoryHeader : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismCategoryHeader) {}
		SLATE_ARGUMENT(FText, Title)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements,
		int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override;
};

/** The row between Prism's categories and the engine's. It has nothing to open, so it takes no clicks. */
class SPrismCategoryDivider : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismCategoryDivider) {}
		SLATE_ARGUMENT(FText, Title)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect, FSlateWindowElementList& Elements,
		int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override;
	virtual FReply OnMouseButtonDown(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
	virtual FReply OnMouseButtonDoubleClick(const FGeometry&, const FPointerEvent&) override { return FReply::Handled(); }
};
