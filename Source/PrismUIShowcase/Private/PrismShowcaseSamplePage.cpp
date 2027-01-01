#include "PrismShowcaseSamplePage.h"

#include "Core/PrismNotificationLibrary.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismProgressBar.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTileView.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseSamplePage)

namespace PrismShowcaseSamplePagePrivate
{
	constexpr float LargestValue = 50.f;
	const FName NotificationId(TEXT("PrismShowcaseSample"));
}

void UPrismShowcaseSamplePage::NativeConstruct()
{
	Super::NativeConstruct();
	Bag->OnItemSelectionChanged().AddUObject(this, &ThisClass::HandleItemChosen);
	EquipButton->OnClicked().AddUObject(this, &ThisClass::HandleEquip);
	DropButton->OnClicked().AddUObject(this, &ThisClass::HandleDrop);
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
	UPrismNotificationLibrary::ShowPrismNotification(this, Item->Data.Name, bEquip ? INVTEXT("Equipped.") : INVTEXT("Taken off."),
		bEquip ? EPrismNotificationKind::Success : EPrismNotificationKind::Info, PrismShowcaseSamplePagePrivate::NotificationId, Item->Data.Icon,
		0.f, false, 0, GetOwningPlayer());
	RefreshItem();
}

void UPrismShowcaseSamplePage::HandleDrop()
{
	UPrismShowcaseItem* Item = ChosenItem;
	if (!Item || Item->IsEmpty())
	{
		return;
	}
	if (--Item->Data.Count <= 0)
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

void UPrismShowcaseSamplePage::RefreshItem()
{
	using namespace PrismShowcaseSamplePagePrivate;
	UPrismShowcaseItem* Item = ChosenItem;
	const bool bShown = Item && !Item->IsEmpty();
	// Hidden, not collapsed: the bag beside it keeps its width.
	ItemPanel->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
	EquipButton->SetIsEnabled(bShown);
	DropButton->SetIsEnabled(bShown);
	if (Item)
	{
		if (UPrismShowcaseItemEntry* Tile = Cast<UPrismShowcaseItemEntry>(Bag->GetEntryWidgetFromItem(Item)))
		{
			Tile->Refresh();
		}
	}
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
