#include "PrismShowcaseItem.h"

#include "Widgets/PrismBadge.h"
#include "Widgets/PrismText.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseItem)

TArray<UObject*> UPrismShowcaseItem::MakeList(UObject* Outer, const TArray<FPrismShowcaseItemData>& Items, int32 MinCount)
{
	TArray<UObject*> List;
	for (int32 Index = 0; Index < FMath::Max(Items.Num(), MinCount); ++Index)
	{
		UPrismShowcaseItem* Item = NewObject<UPrismShowcaseItem>(Outer);
		if (Items.IsValidIndex(Index))
		{
			Item->Data = Items[Index];
		}
		List.Add(Item);
	}
	return List;
}

void UPrismShowcaseItemEntry::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	Refresh();
}

void UPrismShowcaseItemEntry::Refresh()
{
	const UPrismShowcaseItem* Item = GetListItem<UPrismShowcaseItem>();
	if (!Item)
	{
		return;
	}
	const FPrismShowcaseItemData& Data = Item->Data;
	if (bShowName)
	{
		SetLabelText(Data.Name);
	}
	if (bShowIcon)
	{
		SetLeadingIconName(Data.Icon);
	}
	if (CountText)
	{
		CountText->SetText(FText::AsCultureInvariant(FString::Printf(TEXT("x%d"), Data.Count)));
	}
	if (CountBadge)
	{
		CountBadge->SetCount(!Item->IsEmpty() && Data.Count > 1 ? Data.Count : 0);
	}
	if (NewBadge)
	{
		NewBadge->SetCount(!Item->IsEmpty() && Data.bNew ? 1 : 0);
	}
}
