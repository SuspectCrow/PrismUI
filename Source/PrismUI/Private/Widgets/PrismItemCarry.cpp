#include "Widgets/PrismItemCarry.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Core/PrismSounds.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/WidgetPath.h"
#include "Slate/SPrismDropMark.h"
#include "Styles/PrismDragStyle.h"
#include "Widgets/PrismItemDrag.h"
#include "Widgets/PrismTileView.h"

namespace PrismItemCarryPrivate
{
	/** How far from a view's edge the pointer makes it scroll, and at most this share of a short view. In the view's units. */
	constexpr float EdgeZone = 44.f;
	constexpr float LargestEdgeShare = 0.33f;
	/** The pointer may be this share of the zone outside of the view: people aim at the edge, not inside it. */
	constexpr float ZoneOutside = 0.5f;

	/** A place to the side counts this much further away than one straight ahead. */
	constexpr double SidewaysCost = 2.0;
	/** A place in another view is ahead only when its centre is past this share of the current tile. */
	constexpr double LeastAhead = 0.4;

	/** Game thread only. */
	TSharedPtr<FPrismItemCarry> Active;

	TArray<TWeakObjectPtr<UPrismTileView>>& Views()
	{
		static TArray<TWeakObjectPtr<UPrismTileView>> All;
		return All;
	}

	FVector2D ToVector(EUINavigation Direction)
	{
		switch (Direction)
		{
		case EUINavigation::Left: return FVector2D(-1.0, 0.0);
		case EUINavigation::Right: return FVector2D(1.0, 0.0);
		case EUINavigation::Up: return FVector2D(0.0, -1.0);
		case EUINavigation::Down: return FVector2D(0.0, 1.0);
		default: return FVector2D::ZeroVector;
		}
	}

	bool IsFocusIn(const UPrismTileView& View, int32 UserIndex)
	{
		const TSharedPtr<SWidget> Slate = View.GetCachedWidget();
		return Slate && (Slate->HasUserFocus(UserIndex).IsSet() || Slate->HasUserFocusedDescendants(UserIndex));
	}
}

UPrismItemDrag* FPrismItemCarry::Begin(UPrismTileView& View, UObject& Item, bool bWithKeys)
{
	using namespace PrismItemCarryPrivate;
	if (Active)
	{
		Active->Cancel(/*bWithSound*/ false);
	}
	UPrismItemDrag* Drag = NewObject<UPrismItemDrag>(GetTransientPackage(), View.GetItemDragClass());
	Drag->Payload = &Item;
	Drag->SourceView = &View;
	const TStrongObjectPtr<UPrismItemDrag> Keep(Drag);
	View.OnCanPickUp.Broadcast(Drag);
	if (Drag->bRefused || Active || !IsUsable(View))
	{
		return nullptr;
	}

	const TSharedRef<FPrismItemCarry> Carry = MakeShared<FPrismItemCarry>();
	Carry->Drag = Keep;
	Carry->bWithKeys = bWithKeys;
	const ULocalPlayer* Player = View.GetOwningLocalPlayer();
	Carry->UserIndex = Player ? Player->GetControllerId() : 0;
	Active = Carry;
	Carry->Start(View);
	return Active == Carry ? Drag : nullptr;
}

void FPrismItemCarry::Start(UPrismTileView& Source)
{
	FSlateApplication& SlateApp = FSlateApplication::Get();
	// Ahead of CommonUI, which has the same kind.
	SlateApp.RegisterInputPreProcessor(AsShared(), FInputPreprocessorRegistrationKey{ EInputPreProcessorType::Game, 0 });
	SlateApp.OnApplicationActivationStateChanged().AddSP(this, &FPrismItemCarry::HandleActivationChanged);

	Source.ShowDragGhost(*Drag->Payload);
	if (bWithKeys)
	{
		MoveTo(Source, *Drag->Payload);
	}
	else
	{
		SetTarget(&Source, Drag->Payload);
	}
	SetPaleTile(Source.GetEntryWidgetFromItem(Drag->Payload));
	UpdateGhost();
	PrismSounds::Play(Source, Source.GetEffectiveDragLook().PickUpSound);
	Source.OnDragStateChanged.Broadcast(true);
}

FPrismItemCarry* FPrismItemCarry::GetActive()
{
	return PrismItemCarryPrivate::Active.Get();
}

void FPrismItemCarry::HandleSlateDragEnded(const UPrismItemDrag& InDrag, bool bTaken)
{
	FPrismItemCarry* Carry = GetActive();
	if (Carry && Carry->Drag.Get() == &InDrag)
	{
		Carry->Cancel(/*bWithSound*/ !bTaken);
	}
}

void FPrismItemCarry::AddView(UPrismTileView& View)
{
	PrismItemCarryPrivate::Views().AddUnique(&View);
}

void FPrismItemCarry::RemoveView(const UPrismTileView& View)
{
	PrismItemCarryPrivate::Views().RemoveAll([&View](const TWeakObjectPtr<UPrismTileView>& Each) { return !Each.IsValid() || Each.Get() == &View; });
}

void FPrismItemCarry::HandleViewReleased(const UPrismTileView& View)
{
	RemoveView(View);
	FPrismItemCarry* Carry = GetActive();
	if (!Carry)
	{
		return;
	}
	if (Carry->Drag->SourceView.Get() == &View)
	{
		Carry->Cancel(/*bWithSound*/ false);
	}
	else if (Carry->Drag->TargetView.Get() == &View)
	{
		Carry->SetTarget(nullptr, nullptr);
	}
}

void FPrismItemCarry::End()
{
	using namespace PrismItemCarryPrivate;
	if (bEnded)
	{
		return;
	}
	bEnded = true;
	const TSharedRef<FPrismItemCarry> KeepAlive = AsShared();
	Active.Reset();

	FSlateApplication& SlateApp = FSlateApplication::Get();
	SlateApp.UnregisterInputPreProcessor(KeepAlive);
	SlateApp.OnApplicationActivationStateChanged().RemoveAll(this);

	if (UPrismTileView* Target = Drag->TargetView.Get())
	{
		Target->HideDropMark();
	}
	SetPaleTile(nullptr);
	if (UPrismTileView* Source = Drag->SourceView.Get())
	{
		Source->HideDragGhost();
		Source->OnDragStateChanged.Broadcast(false);
	}
}

void FPrismItemCarry::Cancel(bool bWithSound)
{
	if (bEnded)
	{
		return;
	}
	const TSharedRef<FPrismItemCarry> KeepAlive = AsShared();
	UPrismTileView* Source = Drag->SourceView.Get();
	UObject* Item = Drag->Payload;
	const bool bFocusInViews = bWithKeys && bFocusArrived && FindViews().ContainsByPredicate([this](const UPrismTileView* View)
	{
		return PrismItemCarryPrivate::IsFocusIn(*View, UserIndex);
	});
	End();
	if (bWithSound && Source)
	{
		PrismSounds::Play(*Source, Source->GetEffectiveDragLook().CancelSound);
	}
	if (bWithKeys)
	{
		// Back to where the item is, unless the focus went somewhere else of its own.
		if (bFocusInViews && Source && IsUsable(*Source) && Source->GetIndexForItem(Item) != INDEX_NONE)
		{
			Source->FocusItem(*Item, UserIndex);
		}
	}
	else if (FSlateApplication::Get().IsDragDropping())
	{
		FSlateApplication::Get().CancelDragDrop();
	}
}

bool FPrismItemCarry::Drop()
{
	UPrismTileView* Target = Drag->TargetView.Get();
	if (!Target || !Drag->TargetItem || IsOverOwnPlace())
	{
		Cancel();
		return true;
	}
	// The game may have changed since the item came over this place.
	const TSharedRef<FPrismItemCarry> KeepAlive = AsShared();
	AskGame();
	if (bEnded)
	{
		return true;
	}
	if (Drag->bRefused)
	{
		PrismSounds::Play(*Target, Target->GetEffectiveDragLook().RefuseSound);
		if (bWithKeys)
		{
			ShowMark();
			return false;
		}
		Cancel(/*bWithSound*/ false);
		return true;
	}
	End();
	const uint32 SoundsBefore = PrismSounds::GetPlayCount();
	const FName DropSound = Target->GetEffectiveDragLook().DropSound;
	const TWeakObjectPtr<UPrismTileView> WeakTarget = Target;
	Target->OnItemDropped.Broadcast(Drag.Get());
	if (WeakTarget.IsValid() && PrismSounds::GetPlayCount() == SoundsBefore)
	{
		PrismSounds::Play(*WeakTarget, DropSound);
	}
	return true;
}

bool FPrismItemCarry::IsOverOwnPlace() const
{
	return Drag->TargetItem == Drag->Payload && Drag->TargetView == Drag->SourceView;
}

void FPrismItemCarry::SetTarget(UPrismTileView* View, UObject* Item)
{
	if (!Item)
	{
		View = nullptr;
	}
	UPrismTileView* Before = Drag->TargetView.Get();
	if (Before == View && Drag->TargetItem == Item)
	{
		return;
	}
	if (Before)
	{
		Before->HideDropMark();
	}
	Drag->TargetView = View;
	Drag->TargetItem = Item;
	const TSharedRef<FPrismItemCarry> KeepAlive = AsShared();
	AskGame();
	if (!bEnded)
	{
		ShowMark();
	}
}

void FPrismItemCarry::AskGame()
{
	Drag->bRefused = false;
	Drag->Reason = FText::GetEmpty();
	UPrismTileView* Target = Drag->TargetView.Get();
	if (Target && !IsOverOwnPlace())
	{
		Target->OnCanDrop.Broadcast(Drag.Get());
	}
}

void FPrismItemCarry::ShowMark()
{
	UPrismTileView* Target = Drag->TargetView.Get();
	if (Target && !IsOverOwnPlace())
	{
		Target->ShowDropMark(*Drag->TargetItem, !Drag->bRefused, Drag->Reason);
	}
}

bool FPrismItemCarry::IsUsable(const UPrismTileView& View)
{
	const TSharedPtr<SWidget> Slate = View.GetCachedWidget();
	FWidgetPath Path;
	if (!Slate || !FSlateApplication::Get().FindPathToWidget(Slate.ToSharedRef(), Path))
	{
		return false;
	}
	for (int32 Index = 0; Index < Path.Widgets.Num(); ++Index)
	{
		if (!Path.Widgets[Index].Widget->IsEnabled())
		{
			return false;
		}
	}
	return true;
}

TArray<UPrismTileView*, TInlineAllocator<4>> FPrismItemCarry::FindViews() const
{
	TArray<UPrismTileView*, TInlineAllocator<4>> Result;
	const UPrismTileView* Source = Drag->SourceView.Get();
	for (const TWeakObjectPtr<UPrismTileView>& Weak : PrismItemCarryPrivate::Views())
	{
		UPrismTileView* View = Weak.Get();
		if (View && Source && View->GetWorld() == Source->GetWorld() && View->GetOwningLocalPlayer() == Source->GetOwningLocalPlayer() && IsUsable(*View))
		{
			Result.Add(View);
		}
	}
	return Result;
}

void FPrismItemCarry::Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor)
{
	using namespace PrismItemCarryPrivate;
	if (bEnded)
	{
		return;
	}
	const TSharedRef<FPrismItemCarry> KeepAlive = AsShared();
	const UPrismTileView* Source = Drag->SourceView.Get();
	// Its screen closed, or the game took the item away meanwhile.
	if (!Source || !IsUsable(*Source) || Source->GetIndexForItem(Drag->Payload) == INDEX_NONE)
	{
		Cancel(/*bWithSound*/ false);
		return;
	}
	if (bWithKeys)
	{
		const bool bFocusInViews = FindViews().ContainsByPredicate([this](const UPrismTileView* View) { return IsFocusIn(*View, UserIndex); });
		if (bFocusArrived && !bFocusInViews)
		{
			// A dialog opened, or the game moved the focus.
			Cancel(/*bWithSound*/ false);
			return;
		}
		bFocusArrived |= bFocusInViews;
	}
	else
	{
		if (!SlateApp.IsDragDropping())
		{
			Cancel(/*bWithSound*/ false);
			return;
		}
		ScrollAtEdges(DeltaTime);
	}
	SetPaleTile(Source->GetEntryWidgetFromItem(Drag->Payload));
	UpdateGhost();
	if (UPrismTileView* Target = Drag->TargetView.Get())
	{
		Target->UpdateDropMark();
	}
}

void FPrismItemCarry::ScrollAtEdges(float DeltaTime)
{
	using namespace PrismItemCarryPrivate;
	const FVector2D Pointer = FSlateApplication::Get().GetCursorPos();
	for (UPrismTileView* View : FindViews())
	{
		const FGeometry& Geometry = View->GetCachedGeometry();
		const FVector2D Local = Geometry.AbsoluteToLocal(Pointer);
		const FVector2D Size = Geometry.GetLocalSize();
		const bool bVertical = View->GetOrientation() == Orient_Vertical;
		const double Along = bVertical ? Local.Y : Local.X;
		const double Length = bVertical ? Size.Y : Size.X;
		const double Across = bVertical ? Local.X : Local.Y;
		const double Breadth = bVertical ? Size.X : Size.Y;
		const double Zone = FMath::Min<double>(EdgeZone, Length * LargestEdgeShare);
		if (Zone <= 0.0 || Across < 0.0 || Across > Breadth || Along < -Zone * ZoneOutside || Along > Length + Zone * ZoneOutside)
		{
			continue;
		}
		const double Share = Along < Zone ? (Along - Zone) / Zone : Along > Length - Zone ? (Along - Length + Zone) / Zone : 0.0;
		View->ScrollWhileDragging(static_cast<float>(FMath::Clamp(Share, -1.0, 1.0)), DeltaTime);
	}
}

void FPrismItemCarry::SetPaleTile(UUserWidget* Tile)
{
	if (PaleTile.Get() == Tile)
	{
		return;
	}
	// On the Slate widget only: what the widget has as its Render Opacity stays the game's.
	if (const TSharedPtr<SWidget> Before = PaleTile.IsValid() ? PaleTile->GetCachedWidget() : nullptr)
	{
		Before->SetRenderOpacity(OpacityBefore);
	}
	PaleTile = Tile;
	const UPrismTileView* Source = Drag->SourceView.Get();
	if (const TSharedPtr<SWidget> Slate = Tile && Source ? Tile->GetCachedWidget() : nullptr)
	{
		OpacityBefore = Slate->GetRenderOpacity();
		Slate->SetRenderOpacity(OpacityBefore * Source->GetEffectiveDragLook().SourceOpacity);
	}
}

void FPrismItemCarry::UpdateGhost()
{
	UPrismTileView* Source = Drag->SourceView.Get();
	if (!Source)
	{
		return;
	}
	if (!bWithKeys)
	{
		Source->MoveDragGhost(UWidgetLayoutLibrary::GetMousePositionOnViewport(Source));
		return;
	}
	UPrismTileView* Target = Drag->TargetView.Get();
	FBox2D Place;
	if (Target && Target->GetTileRectangle(*Drag->TargetItem, Place))
	{
		Source->MoveDragGhost(Place.GetCenter() + Place.GetSize() * Source->GetEffectiveDragLook().CarriedOffset);
	}
}

void FPrismItemCarry::HandleActivationChanged(bool bIsActive)
{
	if (!bIsActive)
	{
		Cancel(/*bWithSound*/ false);
	}
}

void FPrismItemCarry::MoveTo(UPrismTileView& View, UObject& Item)
{
	const TSharedRef<FPrismItemCarry> KeepAlive = AsShared();
	SetTarget(&View, &Item);
	if (!bEnded)
	{
		View.FocusItem(Item, UserIndex);
	}
}

void FPrismItemCarry::Move(EUINavigation Direction)
{
	UPrismTileView* View = Drag->TargetView.Get();
	if (!View || !Drag->TargetItem)
	{
		return;
	}
	if (UObject* Next = View->FindNeighbour(*Drag->TargetItem, Direction, /*bAcrossLines*/ false))
	{
		MoveTo(*View, *Next);
		return;
	}
	UPrismTileView* OtherView = nullptr;
	UObject* OtherItem = nullptr;
	if (FindBeyond(Direction, OtherView, OtherItem))
	{
		MoveTo(*OtherView, *OtherItem);
	}
	else if (UObject* Wrapped = View->FindNeighbour(*Drag->TargetItem, Direction, /*bAcrossLines*/ true))
	{
		MoveTo(*View, *Wrapped);
	}
}

bool FPrismItemCarry::FindBeyond(EUINavigation Direction, UPrismTileView*& OutView, UObject*& OutItem) const
{
	using namespace PrismItemCarryPrivate;
	const UPrismTileView* Current = Drag->TargetView.Get();
	FBox2D From;
	if (!Current->GetTileRectangle(*Drag->TargetItem, From))
	{
		return false;
	}
	const FVector2D Ahead = ToVector(Direction);
	const FVector2D Aside(FMath::Abs(Ahead.Y), FMath::Abs(Ahead.X));
	const double Least = FVector2D::DotProduct(From.GetSize(), Ahead.GetAbs()) * LeastAhead;
	double Best = UE_BIG_NUMBER;
	for (UPrismTileView* View : FindViews())
	{
		if (View == Current)
		{
			continue;
		}
		View->ForEachShownTile([&](UObject& Item, const FBox2D& Place)
		{
			const FVector2D Way = Place.GetCenter() - From.GetCenter();
			const double Distance = FVector2D::DotProduct(Way, Ahead);
			const double Cost = Distance + FMath::Abs(FVector2D::DotProduct(Way, Aside)) * SidewaysCost;
			if (Distance > Least && Cost < Best)
			{
				Best = Cost;
				OutView = View;
				OutItem = &Item;
			}
		});
	}
	return OutItem != nullptr;
}
