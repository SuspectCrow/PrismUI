#include "Slate/SPrismDropMark.h"

#include "Layout/ArrangedChildren.h"
#include "Layout/Children.h"
#include "Slate/SPrismShape.h"

void SPrismDropMark::Construct(const FArguments& InArgs)
{
	SetVisibility(EVisibility::Collapsed);
	// A tile that is half scrolled away is marked only as far as it shows.
	SetClipping(EWidgetClipping::ClipToBounds);
	ChildSlot
	[
		SAssignNew(Mark, SPrismShape)
	];
}

void SPrismDropMark::SetShape(const FPrismShapeDesc& Shape)
{
	Mark->SetShape(Shape);
}

void SPrismDropMark::Show(const TSharedRef<SWidget>& InTile)
{
	if (Tile.Pin() != InTile)
	{
		Tile = InTile;
		bPlaced = false;
		SetVisibility(EVisibility::HitTestInvisible);
	}
}

void SPrismDropMark::Hide()
{
	Tile.Reset();
	bPlaced = false;
	SetVisibility(EVisibility::Collapsed);
}

TSharedRef<SWidget> SPrismDropMark::GetMarkWidget() const
{
	return Mark.ToSharedRef();
}

const SWidget& SPrismDropMark::FindVisibleTile(const SWidget& Row)
{
	const FChildren* Children = const_cast<SWidget&>(Row).GetChildren();
	return Children && Children->Num() == 1 ? *Children->GetChildAt(0) : Row;
}

int32 SPrismDropMark::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const TSharedPtr<SWidget> Row = Tile.Pin();
	if (!Row)
	{
		return LayerId;
	}
	// The tiles lie below this widget, so they were painted before it, in this same frame.
	const FGeometry& TileGeometry = FindVisibleTile(*Row).GetPaintSpaceGeometry();
	TilePosition = AllottedGeometry.AbsoluteToLocal(TileGeometry.GetAbsolutePosition());
	TileSize = AllottedGeometry.AbsoluteToLocal(TileGeometry.GetAbsolutePositionAtCoordinates(FVector2f::UnitVector)) - TilePosition;
	bPlaced = TileSize.X > 0.f && TileSize.Y > 0.f;
	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}

void SPrismDropMark::OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const
{
	ArrangedChildren.AddWidget(AllottedGeometry.MakeChild(Mark.ToSharedRef(), TileSize, FSlateLayoutTransform(TilePosition)));
}
