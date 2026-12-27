#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "Widgets/SLeafWidget.h"

/**
 * An icon, for Prism Icon and for a Prism Rich Text's <icon id="Coin"/>: a texture or a material drawn at a size, or a
 * grey checkerboard where the theme has no such icon, so the gap shows on screen and not only in the log.
 */
class SPrismIcon : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismIcon)
		: _Resource(nullptr)
		, _Size(FVector2f::ZeroVector)
		, _Tint(FLinearColor::White)
		, _bUseContentColor(false)
		, _bMissing(false)
	{
	}
		/** The texture or material. Null keeps the space empty (an icon still loading), unless bMissing. */
		SLATE_ARGUMENT(UObject*, Resource)
		SLATE_ARGUMENT(FVector2f, Size)
		/** Multiplies the icon's own colours: white keeps them. */
		SLATE_ARGUMENT(FLinearColor, Tint)
		/** Tints with the colour of the content around it (Slate's foreground) instead of Tint. */
		SLATE_ARGUMENT(bool, bUseContentColor)
		/** Draws the checkerboard instead of the icon. */
		SLATE_ARGUMENT(bool, bMissing)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Changes what is drawn; the arguments' meanings. Asks for a new layout only when the size changes. */
	void SetIcon(UObject* InResource, const FVector2f& InSize, bool bInMissing);
	void SetTint(const FLinearColor& InTint, bool bInUseContentColor);

	/** For tests and tools. */
	bool IsMissing() const { return bMissing; }
	/**
	 * Whether painting draws the checkerboard: when missing, and when the material has stopped being a User Interface
	 * one since it was set (its Material Domain changed in the editor), which Slate would draw as nothing.
	 */
	bool DrawsCheckerboard() const;
	const UObject* GetResource() const { return Resource.Get(); }
	const FLinearColor& GetTint() const { return Tint; }
	/** The colour the icon is multiplied with where the content's colour is Foreground, before the widget's own opacity. */
	const FLinearColor& GetDrawnTint(const FLinearColor& Foreground) const { return bUseContentColor ? Foreground : Tint; }

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	FSlateBrush Brush;
	/** The owner keeps the resource loaded (a theme's asset handle, a widget's property), not the brush: painting checks it is still there. */
	TWeakObjectPtr<UObject> Resource;
	FVector2f Size = FVector2f::ZeroVector;
	FLinearColor Tint = FLinearColor::White;
	bool bUseContentColor = false;
	bool bMissing = false;
};
