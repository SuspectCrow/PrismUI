#include "PrismShowcaseSamplePage.h"

#include "Core/PrismNotificationLibrary.h"
#include "Extensions/UIComponentUserWidgetExtension.h"
#include "Widgets/PrismIcon.h"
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
	const FName SplitId(TEXT("Split"));
	const FName FavoriteId(TEXT("Favorite"));
	const FName DropId(TEXT("Drop"));
}

void UPrismShowcaseSamplePage::NativeConstruct()
{
	Super::NativeConstruct();
	Bag->OnItemSelectionChanged().AddUObject(this, &ThisClass::HandleItemChosen);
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
		ChosenItem = Cast<UPrismShowcaseItem>(BagItems[0]);
	}
	Bag->SetSelectedItem(ChosenItem.Get());
	RefreshItem();
}

void UPrismShowcaseSamplePage::NativeDestruct()
{
	Bag->OnItemSelectionChanged().RemoveAll(this);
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
	const bool bEquip = EquippedItem != Item;
	EquippedItem = bEquip ? Item : nullptr;
	Notify(Item->Data.Name, bEquip ? INVTEXT("Equipped.") : INVTEXT("Taken off."), bEquip ? EPrismNotificationKind::Success : EPrismNotificationKind::Info, Item->Data.Icon);
	RefreshItem();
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
		if (EquippedItem == Item)
		{
			EquippedItem = nullptr;
		}
		if (DropButton->HasUserFocus(GetOwningPlayer()))
		{
			// The button goes with its item.
			Bag->SetFocus();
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
		const FText WhyNotSplit = Item->Data.Count < 2 ? INVTEXT("There is only one.") : !FindEmptyPlace() ? INVTEXT("The bag is full.") : FText::GetEmpty();
		Rows.Add(UPrismMenuItem::MakePrismMenuHeading(Item->Data.Name));
		Rows.Add(UPrismMenuItem::MakePrismMenuItem(EquipId, EquippedItem == Item ? INVTEXT("Take off") : INVTEXT("Equip"), TEXT("Shield")));
		Rows.Last()->InputAction = EquipButton->GetEnhancedInputAction();
		Rows.Add(UPrismMenuItem::MakePrismSubmenu(INVTEXT("Send to"), TEXT("Next"), {
			UPrismMenuItem::MakePrismMenuItem(SendToChestId, INVTEXT("The chest"), NAME_None),
			UPrismMenuItem::MakePrismMenuItem(SendToCampId, INVTEXT("The camp"), NAME_None) }));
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
	else if (ItemId == SendToChestId || ItemId == SendToCampId)
	{
		Notify(Item->Data.Name, ItemId == SendToChestId ? INVTEXT("Sent to the chest.") : INVTEXT("Sent to the camp."), EPrismNotificationKind::Success, Item->Data.Icon);
		TakeOut(Item->Data.Count);
	}
	else if (ItemId == SplitId)
	{
		if (UPrismShowcaseItem* Place = FindEmptyPlace())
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

UPrismShowcaseItem* UPrismShowcaseSamplePage::FindEmptyPlace() const
{
	for (UObject* Each : Bag->GetListItems())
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
	if (UPrismShowcaseItemEntry* Tile = Bag->GetEntryWidgetFromItem<UPrismShowcaseItemEntry>(Item))
	{
		Tile->Refresh();
	}
}

void UPrismShowcaseSamplePage::RefreshItem()
{
	using namespace PrismShowcaseSamplePagePrivate;
	UPrismShowcaseItem* Item = ChosenItem;
	const bool bShown = Item && !Item->IsEmpty();
	// Hidden, not collapsed: the bag beside it keeps its width.
	ItemPanel->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
	EquipButton->SetIsEnabled(bShown);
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
	EquipButton->SetLabelText(EquippedItem == Item ? INVTEXT("Take off") : INVTEXT("Equip"));
}
