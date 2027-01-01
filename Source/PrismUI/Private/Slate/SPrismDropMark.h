#pragma once

#include "CoreMinimal.h"
#include "Rendering/PrismShapeDesc.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SPrismShape;

/**
 * Marks one tile of a tile view: the place a carried item is over. It lies over all the tiles and draws its shape where
 * the marked tile has just been painted, so it stays on it while the view scrolls.
 */
class SPrismDropMark : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismDropMark) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetShape(const FPrismShapeDesc& Shape);

	/** Puts the mark on a tile. */
	void Show(const TSharedRef<SWidget>& InTile);
	void Hide();
	bool IsShown() const { return Tile.IsValid(); }

	/** Whether the shape has been drawn on the tile of the last Show: its widget then has the tile's place. */
	bool IsPlaced() const { return bPlaced; }

	/** The widget that has the marked tile's place and size. */
	TSharedRef<SWidget> GetMarkWidget() const;

	/** The part of a tile the player sees: without the space the view puts around it. */
	static const SWidget& FindVisibleTile(const SWidget& Row);

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual void OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const override;
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

private:
	TSharedPtr<SPrismShape> Mark;
	TWeakPtr<SWidget> Tile;
	mutable FVector2f TilePosition = FVector2f::ZeroVector;
	mutable FVector2f TileSize = FVector2f::ZeroVector;
	mutable bool bPlaced = false;
};
