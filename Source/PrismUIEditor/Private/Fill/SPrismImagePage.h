#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FPrismFillEdit;
class SPrismShape;

/**
 * The fill on a shape of the edited widget's size, over a checkerboard: the same mesh as in the game, made smaller when it
 * does not fit. It looks at the fill each frame it is seen, as every row of the panel does.
 */
class SPrismFillPreview : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismFillPreview) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& InFill);
	virtual void Tick(const FGeometry& Geometry, const double Time, const float DeltaTime) override;

private:
	void Update();

	TSharedPtr<FPrismFillEdit> Fill;
	TSharedPtr<SPrismShape> Shape;
};

/** An image in the fill window: how it lies on the shape, the texture, and its fit, tiles and tint. */
class SPrismImagePage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismImagePage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& Fill);

private:
	/** The preview is also a button that picks the texture: it is what a person clicks first. */
	static TSharedRef<SWidget> MakePreview(const TSharedRef<FPrismFillEdit>& Fill);
};
