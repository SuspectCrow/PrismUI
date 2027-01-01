#include "PrismShowcaseSamplePage.h"

#include "Core/PrismNotificationLibrary.h"
#include "Extensions/UIComponentUserWidgetExtension.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismItemDrag.h"
#include "Widgets/PrismMenuComponent.h"
#include "Widgets/PrismProgressBar.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTileView.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseSamplePage)

namespace PrismShowcaseSamplePagePrivate
{
	constexpr float LargestValue = 50.f;
	const FName NotificationId(TEXT("PrismShowcaseSample"));

	// The rows of the bag's menu.
	const FName EquipId(TEXT("Equip"));
	const FName SendToChestId(TEXT("SendToChest"));
	const FName SendToCampId(TEXT("SendToCamp"));
	const FName MoveId(TEXT("Move"));
	const FName SplitId(TEXT("Split"));
	const FName FavoriteId(TEXT("Favorite"));
	const FName DropId(TEXT("Drop"));
}

void UPrismShowcaseSamplePage::NativeConstruct()
{
	Super::NativeConstruct();
	for (UPrismTileView* View : GetViews())
	{
		View->OnItemSelectionChanged().AddUObject(this, &ThisClass::HandleItemChosen);
		View->OnCanPickUp.AddUniqueDynamic(this, &ThisClass::HandleCanPickUp);
		View->OnCanDrop.AddUniqueDynamic(this, &ThisClass::HandleCanDrop);
		View->OnItemDropped.AddUniqueDynamic(this, &ThisClass::HandleItemDropped);
	}
	EquipButton->OnClicked().AddUObject(this, &ThisClass::HandleEquip);
	DropButton->OnClicked().AddUObject(this, &ThisClass::HandleDrop);
	if (UPrismMenuComponent* Menu = GetBagMenu())
	{
		Menu->OnMenuOpening.AddUniqueDynamic(this, &ThisClass::HandleMenuOpening);
		Menu->OnItemChosen.AddUniqueDynamic(this, &ThisClass::HandleMenuItem);
	}
	if (Bag->GetNumItems() == 0)
	{
		const TArray<UObject*> BagItems = UPrismShowcaseItem::MakeList(this, Items, Places);
		Bag->SetListItems(BagItems);
		Chest->SetListItems(UPrismShowcaseItem::MakeList(this, ChestItems, ChestPlaces));
		WeaponSlot->SetListItems(UPrismShowcaseItem::MakeList(this, {}, 1));
		ChosenItem = Cast<UPrismShowcaseItem>(BagItems[0]);
	}
	Choose(ChosenItem);
}

void UPrismShowcaseSamplePage::NativeDestruct()
{
	for (UPrismTileView* View : GetViews())
	{
		View->OnItemSelectionChanged().RemoveAll(this);
	}
	EquipButton->OnClicked().RemoveAll(this);
	DropButton->OnClicked().RemoveAll(this);
	UPrismNotificationLibrary::RemovePrismNotification(this, PrismShowcaseSamplePagePrivate::NotificationId, GetOwningPlayer());
	Super::NativeDestruct();
}

void UPrismShowcaseSamplePage::HandleItemChosen(UObject* Item)
{
	if (UPrismShowcaseItem* Chosen = Cast<UPrismShowcaseItem>(Item))
	{
		Chosen->Data.bNew = false;
		ChosenItem = Chosen;
		// One of the three views shows a selection.
		for (UPrismTileView* View : GetViews())
		{
			if (View->GetIndexForItem(Chosen) == INDEX_NONE)
			{
				View->ClearSelection();
			}
		}
		RefreshItem();
	}
}

void UPrismShowcaseSamplePage::HandleEquip()
{
	UPrismShowcaseItem* Item = ChosenItem;
	if (!Item || Item->IsEmpty())
	{
		return;
	}
	const bool bEquip = !IsEquipped(Item);
	UPrismShowcaseItem* To = bEquip ? Cast<UPrismShowcaseItem>(WeaponSlot->GetItemAt(0)) : FindEmptyPlace(*Bag);
	if (!To || !GetWhyNot(Item->Data, bEquip ? WeaponSlot : Bag).IsEmpty())
	{
		return;
	}
	Move(*Item, *To);
	Notify(To->Data.Name, bEquip ? INVTEXT("Equipped.") : INVTEXT("Taken off."), bEquip ? EPrismNotificationKind::Success : EPrismNotificationKind::Info, To->Data.Icon);
}

void UPrismShowcaseSamplePage::HandleCanPickUp(UPrismItemDrag* Drag)
{
	const UPrismShowcaseItem* Item = Cast<UPrismShowcaseItem>(Drag->GetItem());
	if (!Item || Item->IsEmpty())
	{
		Drag->Refuse(FText::GetEmpty());
	}
}

void UPrismShowcaseSamplePage::HandleCanDrop(UPrismItemDrag* Drag)
{
	const UPrismShowcaseItem* From = Cast<UPrismShowcaseItem>(Drag->GetItem());
	const UPrismShowcaseItem* To = Cast<UPrismShowcaseItem>(Drag->GetTargetItem());
	if (From && To)
	{
		// What lies there goes the other way.
		const FText WhyNot = GetWhyNot(From->Data, Drag->GetTargetView());
		const FText WhyNotBack = WhyNot.IsEmpty() && !To->IsEmpty() ? GetWhyNot(To->Data, Drag->GetSourceView()) : WhyNot;
		if (!WhyNotBack.IsEmpty())
		{
			Drag->Refuse(WhyNotBack);
		}
	}
}

void UPrismShowcaseSamplePage::HandleItemDropped(UPrismItemDrag* Drag)
{
	UPrismShowcaseItem* From = Cast<UPrismShowcaseItem>(Drag->GetItem());
	UPrismShowcaseItem* To = Cast<UPrismShowcaseItem>(Drag->GetTargetItem());
	if (From && To)
	{
		Move(*From, *To);
	}
}

FText UPrismShowcaseSamplePage::GetWhyNot(const FPrismShowcaseItemData& Data, const UPrismTileView* View) const
{
	if (View == WeaponSlot && !Data.bWeapon)
	{
		return INVTEXT("Only a weapon fits here.");
	}
	return View == Chest && Data.bStaysInBag ? INVTEXT("This stays in the bag.") : FText::GetEmpty();
}

void UPrismShowcaseSamplePage::Move(UPrismShowcaseItem& From, UPrismShowcaseItem& To)
{
	if (!To.IsEmpty() && !From.Data.bWeapon && From.Data.Name.EqualTo(To.Data.Name))
	{
		To.Data.Count += From.Data.Count;
		From.Data = FPrismShowcaseItemData();
	}
	else
	{
		Swap(From.Data, To.Data);
	}
	RefreshTile(&From);
	Choose(&To);
}

void UPrismShowcaseSamplePage::Choose(UPrismShowcaseItem* Place)
{
	if (UPrismTileView* View = FindView(Place))
	{
		View->SetSelectedItem(Place);
		HandleItemChosen(Place);
	}
}

UPrismTileView* UPrismShowcaseSamplePage::FindView(const UPrismShowcaseItem* Place) const
{
	for (UPrismTileView* View : GetViews())
	{
		if (Place && View->GetIndexForItem(Place) != INDEX_NONE)
		{
			return View;
		}
	}
	return nullptr;
}

void UPrismShowcaseSamplePage::HandleDrop()
{
	TakeOut(1);
}

void UPrismShowcaseSamplePage::TakeOut(int32 Count)
{
	UPrismShowcaseItem* Item = ChosenItem;
	if (!Item || Item->IsEmpty())
	{
		return;
	}
	Item->Data.Count -= Count;
	if (Item->Data.Count <= 0)
	{
		Item->Data = FPrismShowcaseItemData();
		if (DropButton->HasUserFocus(GetOwningPlayer()))
		{
			// The button goes with its item.
			FindView(Item)->SetFocus();
		}
	}
	RefreshItem();
}

UPrismMenuComponent* UPrismShowcaseSamplePage::GetBagMenu() const
{
	const UUIComponentUserWidgetExtension* Components = GetExtension<UUIComponentUserWidgetExtension>();
	return Components ? Cast<UPrismMenuComponent>(Components->GetComponent(UPrismMenuComponent::StaticClass(), Bag->GetFName())) : nullptr;
}

void UPrismShowcaseSamplePage::HandleMenuOpening(UPrismMenuComponent* Component)
{
	TArray<UPrismMenuItem*> Rows;
	const UPrismShowcaseItem* Item = Cast<UPrismShowcaseItem>(Component->GetListItem());
	// An empty place has no menu.
	if (Item && !Item->IsEmpty())
	{
		using namespace PrismShowcaseSamplePagePrivate;
		const FText WhyNotEquip = GetWhyNot(Item->Data, WeaponSlot);
		const FText WhyNotStore = !FindEmptyPlace(*Chest) ? INVTEXT("The chest is full.") : GetWhyNot(Item->Data, Chest);
		const FText WhyNotSplit = Item->Data.Count < 2 ? INVTEXT("There is only one.") : !FindEmptyPlace(*Bag) ? INVTEXT("The bag is full.") : FText::GetEmpty();
		Rows.Add(UPrismMenuItem::MakePrismMenuHeading(Item->Data.Name));
		Rows.Add(UPrismMenuItem::MakePrismMenuItem(EquipId, INVTEXT("Equip"), TEXT("Shield"), /*bDanger*/ false, WhyNotEquip.IsEmpty(), WhyNotEquip));
		Rows.Last()->InputAction = EquipButton->GetEnhancedInputAction();
		Rows.Add(UPrismMenuItem::MakePrismSubmenu(INVTEXT("Send to"), TEXT("Next"), {
			UPrismMenuItem::MakePrismMenuItem(SendToChestId, INVTEXT("The chest"), NAME_None, /*bDanger*/ false, WhyNotStore.IsEmpty(), WhyNotStore),
			UPrismMenuItem::MakePrismMenuItem(SendToCampId, INVTEXT("The camp"), NAME_None) }));
		Rows.Add(UPrismMenuItem::MakePrismMenuItem(MoveId, INVTEXT("Move"), NAME_None));
		Rows.Add(UPrismMenuItem::MakePrismMenuItem(SplitId, INVTEXT("Split"), NAME_None, /*bDanger*/ false, WhyNotSplit.IsEmpty(), WhyNotSplit));
		Rows.Add(UPrismMenuItem::MakePrismMenuCheck(FavoriteId, INVTEXT("Favorite"), Item->Data.bFavorite));
		Rows.Add(UPrismMenuItem::MakePrismMenuSeparator());
		Rows.Add(UPrismMenuItem::MakePrismMenuItem(DropId, INVTEXT("Drop"), TEXT("Delete"), /*bDanger*/ true));
	}
	Component->SetItems(Rows);
}

void UPrismShowcaseSamplePage::HandleMenuItem(FName ItemId, UPrismMenuItem* Row)
{
	using namespace PrismShowcaseSamplePagePrivate;
	// The bag selects what its menu is for, so the item is the one looked at.
	UPrismShowcaseItem* Item = ChosenItem;
	if (!Item || Item->IsEmpty())
	{
		return;
	}
	if (ItemId == EquipId)
	{
		HandleEquip();
	}
	else if (ItemId == SendToChestId)
	{
		if (UPrismShowcaseItem* Place = FindEmptyPlace(*Chest))
		{
			Notify(Item->Data.Name, INVTEXT("Sent to the chest."), EPrismNotificationKind::Success, Item->Data.Icon);
			Swap(Item->Data, Place->Data);
			RefreshTile(Place);
			RefreshItem();
		}
	}
	else if (ItemId == SendToCampId)
	{
		Notify(Item->Data.Name, INVTEXT("Sent to the camp."), EPrismNotificationKind::Success, Item->Data.Icon);
		TakeOut(Item->Data.Count);
	}
	else if (ItemId == MoveId)
	{
		Bag->PickUpItem(Item);
	}
	else if (ItemId == SplitId)
	{
		if (UPrismShowcaseItem* Place = FindEmptyPlace(*Bag))
		{
			Place->Data = Item->Data;
			Place->Data.Count = Item->Data.Count / 2;
			RefreshTile(Place);
			TakeOut(Place->Data.Count);
		}
	}
	else if (ItemId == FavoriteId)
	{
		Item->Data.bFavorite = Row->bChecked;
	}
	else if (ItemId == DropId)
	{
		TakeOut(1);
	}
}

UPrismShowcaseItem* UPrismShowcaseSamplePage::FindEmptyPlace(const UPrismTileView& View)
{
	for (UObject* Each : View.GetListItems())
	{
		UPrismShowcaseItem* Place = Cast<UPrismShowcaseItem>(Each);
		if (Place && Place->IsEmpty())
		{
			return Place;
		}
	}
	return nullptr;
}

void UPrismShowcaseSamplePage::Notify(const FText& Title, const FText& Body, EPrismNotificationKind Kind, FName Icon)
{
	UPrismNotificationLibrary::ShowPrismNotification(this, Title, Body, Kind, PrismShowcaseSamplePagePrivate::NotificationId, Icon, 0.f, false, 0, GetOwningPlayer());
}

void UPrismShowcaseSamplePage::RefreshTile(UPrismShowcaseItem* Item)
{
	const UPrismTileView* View = FindView(Item);
	if (UPrismShowcaseItemEntry* Tile = View ? View->GetEntryWidgetFromItem<UPrismShowcaseItemEntry>(Item) : nullptr)
	{
		Tile->Refresh();
	}
}

void UPrismShowcaseSamplePage::RefreshItem()
{
	using namespace PrismShowcaseSamplePagePrivate;
	UPrismShowcaseItem* Item = ChosenItem;
	const bool bShown = Item && !Item->IsEmpty();
	const bool bEquipped = IsEquipped(Item);
	// Hidden, not collapsed: the bag beside it keeps its width.
	ItemPanel->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
	EquipButton->SetIsEnabled(bShown && Item->Data.bWeapon);
	DropButton->SetIsEnabled(bShown);
	RefreshTile(Item);
	if (!bShown)
	{
		return;
	}
	const FPrismShowcaseItemData& Data = Item->Data;
	ItemIcon->SetIcon(Data.Icon);
	ItemName->SetText(Data.Name);
	ItemDescription->SetText(Data.Description);
	DamageBar->SetPercent(Data.Damage / LargestValue);
	DamageText->SetText(FText::AsCultureInvariant(FString::FromInt(Data.Damage)));
	SpeedBar->SetPercent(Data.Speed / LargestValue);
	SpeedText->SetText(FText::AsCultureInvariant(FString::FromInt(Data.Speed)));
	EquipButton->SetLabelText(bEquipped ? INVTEXT("Take off") : INVTEXT("Equip"));
}
