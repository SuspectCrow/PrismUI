// The Prism Tile View's part in carrying an item: the engine's drag events, and what FPrismItemCarry needs of a view.

#include "Widgets/PrismTileView.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismActionKeys.h"
#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "InputAction.h"
#include "Slate/SPrismDropMark.h"
#include "Slate/SPrismTableViews.h"
#include "Slate/UMGDragDropOp.h"
#include "Widgets/PrismDragGhost.h"
#include "Widgets/PrismItemCarry.h"
#include "Widgets/PrismItemDrag.h"
#include "Widgets/PrismTooltipPresenter.h"

namespace PrismTileViewDragPrivate
{
	/** Without a Move Action in the settings. */
	bool IsBuiltInMoveKey(const FKey& Key)
	{
		return Key == EKeys::M || Key == EKeys::Gamepad_FaceButton_Left;
	}

	/** The carried item, when that is what Slate drags. */
	FPrismItemCarry* FindCarry(const FDragDropEvent& Event)
	{
		const TSharedPtr<FUMGDragDropOp> Operation = Event.GetOperationAs<FUMGDragDropOp>();
		FPrismItemCarry* Carry = FPrismItemCarry::GetActive();
		return Operation && Carry && !Carry->IsWithKeys() && Operation->GetOperation() == Carry->GetDrag() ? Carry : nullptr;
	}

	/** A widget's rectangle in viewport units. */
	FBox2D GetRectangle(const UWidget& WorldContext, const SWidget& Widget)
	{
		UObject* Context = const_cast<UWidget*>(&WorldContext);
		const FGeometry& Geometry = Widget.GetCachedGeometry();
		FVector2D PixelPosition;
		FVector2D TopLeft;
		FVector2D BottomRight;
		USlateBlueprintLibrary::LocalToViewport(Context, Geometry, FVector2D::ZeroVector, PixelPosition, TopLeft);
		USlateBlueprintLibrary::LocalToViewport(Context, Geometry, FVector2D(Geometry.GetLocalSize()), PixelPosition, BottomRight);
		return FBox2D(TopLeft, BottomRight);
	}
}

bool UPrismTileView::UsesItemDrag() const
{
	return bAllowDragDrop && (!DragDropOperationClass || DragDropOperationClass->IsChildOf<UPrismItemDrag>());
}

TSubclassOf<UPrismItemDrag> UPrismTileView::GetItemDragClass() const
{
	return DragDropOperationClass ? TSubclassOf<UPrismItemDrag>(DragDropOperationClass.Get()) : TSubclassOf<UPrismItemDrag>(UPrismItemDrag::StaticClass());
}

const FPrismDragLook& UPrismTileView::GetEffectiveDragLook() const
{
	if (DragStyle)
	{
		return DragStyle->Look;
	}
	const UPrismDragStyle* Named = NamedDragStyle.Get<UPrismDragStyle>();
	return Named ? Named->Look : GetDefault<UPrismDragStyle>()->Look;
}

void UPrismTileView::SetDragStyle(UPrismDragStyle* InStyle)
{
	if (DragStyle != InStyle)
	{
		DragStyle = InStyle;
		ApplyLook();
	}
}

void UPrismTileView::SetDragStyleName(FName InName)
{
	if (DragStyleName != InName)
	{
		DragStyleName = InName;
		ApplyLook();
	}
}

bool UPrismTileView::PickUpItem(UObject* Item)
{
	return Item && UsesItemDrag() && GetIndexForItem(Item) != INDEX_NONE && FPrismItemCarry::Begin(*this, *Item, /*bWithKeys*/ true) != nullptr;
}

void UPrismTileView::CancelItemDrag()
{
	if (GetItemDrag())
	{
		FPrismItemCarry::GetActive()->Cancel();
	}
}

UPrismItemDrag* UPrismTileView::GetItemDrag() const
{
	const FPrismItemCarry* Carry = FPrismItemCarry::GetActive();
	return Carry && Carry->GetDrag()->GetSourceView() == this ? Carry->GetDrag() : nullptr;
}

bool UPrismTileView::HandleViewKey(const FKeyEvent& KeyEvent)
{
	if (KeyEvent.IsRepeat() || KeyEvent.IsAltDown() || KeyEvent.IsControlDown() || KeyEvent.IsCommandDown())
	{
		return false;
	}
	const UInputAction* Action = GetDefault<UPrismUISettings>()->MoveAction.LoadSynchronous();
	if (Action ? !PrismActionKeys::IsMapped(*Action, this, KeyEvent.GetKey()) : !PrismTileViewDragPrivate::IsBuiltInMoveKey(KeyEvent.GetKey()))
	{
		return false;
	}
	const uint32 UserIndex = KeyEvent.GetUserIndex();
	for (const UUserWidget* Entry : GetDisplayedEntryWidgets())
	{
		const TSharedPtr<SWidget> Tile = Entry ? Entry->GetCachedWidget() : nullptr;
		if (Tile && (Tile->HasUserFocus(UserIndex).IsSet() || Tile->HasUserFocusedDescendants(UserIndex)))
		{
			PickUpItem(FindItemOf(Entry));
			return true;
		}
	}
	return false;
}

UDragDropOperation* UPrismTileView::HandleListEntryDragDetected(const FGeometry& MyGeometry, const FPointerEvent& PointerEvent, UUserWidget& EntryWidget)
{
	if (!UsesItemDrag())
	{
		return Super::HandleListEntryDragDetected(MyGeometry, PointerEvent, EntryWidget);
	}
	UObject* Item = FindItemOf(&EntryWidget);
	return Item && bAllowDragging ? FPrismItemCarry::Begin(*this, *Item, /*bWithKeys*/ false) : nullptr;
}

TOptional<EItemDropZone> UPrismTileView::HandleListEntryCanAcceptDrop(const FDragDropEvent& DropEvent, EItemDropZone DropZone, UUserWidget& EntryWidget)
{
	FPrismItemCarry* Carry = PrismTileViewDragPrivate::FindCarry(DropEvent);
	if (!UsesItemDrag() || !Carry)
	{
		return Super::HandleListEntryCanAcceptDrop(DropEvent, DropZone, EntryWidget);
	}
	Carry->SetTarget(this, FindItemOf(&EntryWidget));
	// A tile is a place: an item goes onto it, never before or after it. Refusing waits for the drop, which ends the drag.
	return EItemDropZone::OntoItem;
}

FReply UPrismTileView::HandleListEntryAcceptDrop(const FDragDropEvent& DropEvent, EItemDropZone DropZone, UUserWidget& EntryWidget)
{
	FPrismItemCarry* Carry = PrismTileViewDragPrivate::FindCarry(DropEvent);
	if (!UsesItemDrag() || !Carry)
	{
		return Super::HandleListEntryAcceptDrop(DropEvent, DropZone, EntryWidget);
	}
	Carry->Drop();
	return FReply::Handled().EndDragDrop();
}

void UPrismTileView::HandleListEntryDragEnter(const FDragDropEvent& DropEvent, UUserWidget& EntryWidget)
{
	FPrismItemCarry* Carry = PrismTileViewDragPrivate::FindCarry(DropEvent);
	if (!UsesItemDrag() || !Carry)
	{
		Super::HandleListEntryDragEnter(DropEvent, EntryWidget);
		return;
	}
	Carry->SetTarget(this, FindItemOf(&EntryWidget));
}

void UPrismTileView::HandleListEntryDragLeave(const FDragDropEvent& DropEvent, UUserWidget& EntryWidget)
{
	FPrismItemCarry* Carry = PrismTileViewDragPrivate::FindCarry(DropEvent);
	if (!UsesItemDrag() || !Carry)
	{
		Super::HandleListEntryDragLeave(DropEvent, EntryWidget);
		return;
	}
	if (Carry->GetDrag()->GetTargetView() == this && Carry->GetDrag()->GetTargetItem() == FindItemOf(&EntryWidget))
	{
		Carry->SetTarget(nullptr, nullptr);
	}
}

void UPrismTileView::HandleListEntryDragCancelled(const FDragDropEvent& DropEvent)
{
	// Prism's own ends with its operation (UPrismItemDrag).
	if (!UsesItemDrag())
	{
		Super::HandleListEntryDragCancelled(DropEvent);
	}
}

UObject* UPrismTileView::FindItemOf(const UUserWidget* Entry) const
{
	const TObjectPtrWrapTypeOf<UObject*>* Item = Entry ? ItemFromEntryWidget(*Entry) : nullptr;
	return Item ? *Item : nullptr;
}

void UPrismTileView::FocusItem(UObject& Item, int32 UserIndex)
{
	if (MyTileView)
	{
		StaticCastSharedPtr<SPrismTileView<UObject*>>(MyTileView)->FocusItem(&Item, UserIndex);
	}
}

UObject* UPrismTileView::FindNeighbour(UObject& Item, EUINavigation Direction, bool bAcrossLines) const
{
	const int32 Index = GetIndexForItem(&Item);
	if (!MyTileView || Index == INDEX_NONE)
	{
		return nullptr;
	}
	const int32 Count = GetNumItems();
	const int32 PerLine = StaticCastSharedPtr<SPrismTileView<UObject*>>(MyTileView)->GetItemsPerLine();

	const bool bVertical = GetOrientation() == Orient_Vertical;
	const bool bSideways = Direction == EUINavigation::Left || Direction == EUINavigation::Right;
	int32 Step = Direction == EUINavigation::Right || Direction == EUINavigation::Down ? 1 : -1;
	if (bSideways && GSlateFlowDirection == EFlowDirection::RightToLeft)
	{
		Step = -Step;
	}
	if (bSideways == bVertical)
	{
		// Along the line.
		if (bAcrossLines && !(bWrapHorizontalNavigation && bSideways))
		{
			return nullptr;
		}
		const int32 Next = Index + Step;
		const bool bSameLine = Next >= 0 && Next / PerLine == Index / PerLine;
		return Next >= 0 && Next < Count && (bSameLine || bAcrossLines) ? GetItemAt(Next) : nullptr;
	}
	// To another line. The last one may be too short for this column.
	const int32 Line = Index / PerLine + Step;
	const int32 LastLine = (Count - 1) / PerLine;
	return Line >= 0 && Line <= LastLine ? GetItemAt(FMath::Min(Line * PerLine + Index % PerLine, Count - 1)) : nullptr;
}

bool UPrismTileView::GetTileRectangle(const UObject& Item, FBox2D& OutRectangle) const
{
	const UUserWidget* Entry = GetEntryWidgetFromItem(&Item);
	const TSharedPtr<SWidget> Tile = Entry ? Entry->GetCachedWidget() : nullptr;
	if (!Tile)
	{
		return false;
	}
	OutRectangle = PrismTileViewDragPrivate::GetRectangle(*this, SPrismDropMark::FindVisibleTile(*Tile));
	return true;
}

void UPrismTileView::ForEachShownTile(TFunctionRef<void(UObject&, const FBox2D&)> Visit) const
{
	const TSharedPtr<SWidget> Slate = GetCachedWidget();
	if (!Slate)
	{
		return;
	}
	const FBox2D Shown = PrismTileViewDragPrivate::GetRectangle(*this, *Slate);
	for (const UUserWidget* Entry : GetDisplayedEntryWidgets())
	{
		UObject* Item = FindItemOf(Entry);
		FBox2D Place;
		if (Item && GetTileRectangle(*Item, Place) && Shown.IsInsideOrOn(Place.GetCenter()))
		{
			Visit(*Item, Place);
		}
	}
}

UObject* UPrismTileView::FindItemAt(FVector2D ScreenPosition) const
{
	const TSharedPtr<SWidget> Slate = GetCachedWidget();
	if (Slate && Slate->GetCachedGeometry().IsUnderLocation(ScreenPosition))
	{
		for (const UUserWidget* Entry : GetDisplayedEntryWidgets())
		{
			const TSharedPtr<SWidget> Tile = Entry ? Entry->GetCachedWidget() : nullptr;
			if (Tile && SPrismDropMark::FindVisibleTile(*Tile).GetCachedGeometry().IsUnderLocation(ScreenPosition))
			{
				return FindItemOf(Entry);
			}
		}
	}
	return nullptr;
}

void UPrismTileView::ShowDragGhost(UObject& Item)
{
	const UUserWidget* Entry = GetEntryWidgetFromItem(&Item);
	TSubclassOf<UUserWidget> EntryClass = DragDropVisualEntryClass;
	if (!EntryClass)
	{
		EntryClass = Entry ? TSubclassOf<UUserWidget>(Entry->GetClass()) : GetEntryWidgetClass();
	}
	FBox2D Place;
	const FVector2D TileSize = GetTileRectangle(Item, Place) ? Place.GetSize() : FVector2D(GetEntryWidth(), GetEntryHeight());
	DragGhost = UPrismDragGhost::Show(DragGhost, *this, EntryClass, Item, TileSize, GetEffectiveDragLook());
}

void UPrismTileView::MoveDragGhost(FVector2D Centre)
{
	if (DragGhost)
	{
		DragGhost->MoveTo(Centre);
	}
}

void UPrismTileView::HideDragGhost()
{
	if (DragGhost)
	{
		DragGhost->RemoveFromParent();
	}
}

void UPrismTileView::ShowDropMark(UObject& Item, bool bAllowed, const FText& Reason)
{
	if (!DropMark)
	{
		return;
	}
	const FPrismDragLook& DragLook = GetEffectiveDragLook();
	FPrismShapeDesc Shape;
	(bAllowed ? DragLook.Allowed : DragLook.Refused).Resolve(FPrismThemeRegistry::ResolveTheme(this), Shape);
	DropMark->SetShape(Shape);
	MarkedItem = &Item;

	if (!DropReason && !Reason.IsEmpty())
	{
		DropReason = NewObject<UPrismTooltipPresenter>(this);
		DropReason->Attach(*this, DropMark->GetMarkWidget());
	}
	if (DropReason)
	{
		DropReason->Hide();
		FPrismTooltipSettings Settings;
		Settings.Content.Body = Reason;
		Settings.Style = DragLook.TooltipStyle;
		Settings.StyleName = DragLook.TooltipStyleName;
		Settings.Placement = EPrismTooltipPlacement::Bottom;
		DropReason->SetSettings(Settings);
	}
	UpdateDropMark();
}

void UPrismTileView::HideDropMark()
{
	MarkedItem = nullptr;
	if (DropMark)
	{
		DropMark->Hide();
	}
	if (DropReason)
	{
		DropReason->Hide();
		DropReason->SetSettings(FPrismTooltipSettings());
	}
}

void UPrismTileView::UpdateDropMark()
{
	if (!DropMark || !MarkedItem.IsValid())
	{
		return;
	}
	const UUserWidget* Entry = GetEntryWidgetFromItem(MarkedItem.Get());
	if (const TSharedPtr<SWidget> Tile = Entry ? Entry->GetCachedWidget() : nullptr)
	{
		DropMark->Show(Tile.ToSharedRef());
	}
	else
	{
		// Scrolled out of view, or not scrolled to yet.
		DropMark->Hide();
	}
	if (!DropReason || !DropMark->IsPlaced() || DropReason->GetSettings().Content.IsEmpty())
	{
		return;
	}
	const FBox2D Place = PrismTileViewDragPrivate::GetRectangle(*this, *DropMark->GetMarkWidget());
	if (!DropReason->IsShown())
	{
		DropReason->Show();
	}
	else if (!Place.Equals(ReasonPlace))
	{
		// The view scrolled: the same words, at the place's new position.
		DropReason->SetSettings(FPrismTooltipSettings(DropReason->GetSettings()));
	}
	ReasonPlace = Place;
}

void UPrismTileView::ScrollWhileDragging(float Share, float DeltaTime)
{
	if (MyTileView && Share != 0.f && DragScrollSpeed > 0.f)
	{
		StaticCastSharedPtr<SPrismTileView<UObject*>>(MyTileView)->ScrollAtOnce(Share * DragScrollSpeed * DeltaTime);
	}
}
