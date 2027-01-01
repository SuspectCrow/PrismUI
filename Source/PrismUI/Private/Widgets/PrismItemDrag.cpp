#include "Widgets/PrismItemDrag.h"

#include "Widgets/PrismItemCarry.h"
#include "Widgets/PrismTileView.h"

UPrismTileView* UPrismItemDrag::GetSourceView() const
{
	return SourceView.Get();
}

UPrismTileView* UPrismItemDrag::GetTargetView() const
{
	return TargetView.Get();
}

void UPrismItemDrag::Refuse(const FText& InReason)
{
	bRefused = true;
	Reason = InReason;
}

void UPrismItemDrag::Drop_Implementation(const FPointerEvent& PointerEvent)
{
	Super::Drop_Implementation(PointerEvent);
	// Put down on a widget of the game that took the drop itself: for Prism the item is back where it was.
	FPrismItemCarry::HandleSlateDragEnded(*this, /*bTaken*/ true);
}

void UPrismItemDrag::DragCancelled_Implementation(const FPointerEvent& PointerEvent)
{
	Super::DragCancelled_Implementation(PointerEvent);
	FPrismItemCarry::HandleSlateDragEnded(*this, /*bTaken*/ false);
}
