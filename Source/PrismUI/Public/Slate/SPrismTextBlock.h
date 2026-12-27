#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/Text/STextBlock.h"

class UMaterialInstanceDynamic;

namespace PrismTextBox
{
	/**
	 * Where screen pixels fall in a widget's box, from the geometry it is painted with: OutBox is the local position of
	 * pixel 0,0 (x, y) and the box's size (z, w), OutPerPixel the local step per pixel right (x, y) and down (z, w).
	 * Affine, so a moved, scaled or turned widget is described exactly.
	 */
	PRISMUI_API void MakeMapping(const FGeometry& PaintGeometry, FVector4f& OutBox, FVector4f& OutPerPixel);
}

/**
 * The text block of a Prism Text. Slate tells a text's material only where each letter sits in its line, so a gradient
 * would start again on every letter row; this block tells its gradient material where the whole box is on screen
 * instead (PrismTextBox::MakeMapping), each time it is painted somewhere new. Without a gradient it is a plain text
 * block.
 */
class PRISMUI_API SPrismTextBlock : public STextBlock
{
public:
	SLATE_BEGIN_ARGS(SPrismTextBlock)
		: _SimpleTextMode(false)
	{
	}
		/** As the engine's text block: Simple Text Mode skips the layout for one-line text. */
		SLATE_ARGUMENT(bool, SimpleTextMode)
		/** As the engine's text block: called when the font's faces have finished loading. */
		SLATE_EVENT(FSimpleDelegate, OnAllFontFacesFinishLoading)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** The text gradient material that is given the box, or null. Its owner keeps it alive. */
	void SetBoxMaterial(UMaterialInstanceDynamic* InMaterial);

	UMaterialInstanceDynamic* GetBoxMaterial() const { return BoxMaterial.Get(); }

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	TWeakObjectPtr<UMaterialInstanceDynamic> BoxMaterial;

	/** What the material was last given: set again only when the text is painted somewhere new. */
	mutable FVector4f AppliedBox = FVector4f::Zero();
	mutable FVector4f AppliedPerPixel = FVector4f::Zero();
	mutable bool bBoxApplied = false;
};
