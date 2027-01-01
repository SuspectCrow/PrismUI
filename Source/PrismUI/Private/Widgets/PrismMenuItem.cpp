#include "Widgets/PrismMenuItem.h"

#include "InputAction.h"
#include "UObject/Package.h"

namespace PrismMenuItemPrivate
{
	UPrismMenuItem* NewItem(EPrismMenuItemKind Kind, const FText& Text)
	{
		UPrismMenuItem* Item = NewObject<UPrismMenuItem>(GetTransientPackage());
		Item->Kind = Kind;
		Item->Text = Text;
		return Item;
	}
}

UPrismMenuItem* UPrismMenuItem::MakePrismMenuItem(FName Id, FText Text, FName Icon, bool bDanger, bool bEnabled, FText DisabledReason)
{
	UPrismMenuItem* Item = PrismMenuItemPrivate::NewItem(EPrismMenuItemKind::Item, Text);
	Item->Id = Id;
	Item->Icon = Icon;
	Item->bDanger = bDanger;
	Item->bEnabled = bEnabled;
	Item->DisabledReason = DisabledReason;
	return Item;
}

UPrismMenuItem* UPrismMenuItem::MakePrismMenuCheck(FName Id, FText Text, bool bChecked)
{
	UPrismMenuItem* Item = PrismMenuItemPrivate::NewItem(EPrismMenuItemKind::Check, Text);
	Item->Id = Id;
	Item->bChecked = bChecked;
	return Item;
}

UPrismMenuItem* UPrismMenuItem::MakePrismSubmenu(FText Text, FName Icon, const TArray<UPrismMenuItem*>& Children)
{
	UPrismMenuItem* Item = PrismMenuItemPrivate::NewItem(EPrismMenuItemKind::Item, Text);
	Item->Icon = Icon;
	Item->Children = ObjectPtrWrap(Children);
	return Item;
}

UPrismMenuItem* UPrismMenuItem::MakePrismMenuHeading(FText Text)
{
	return PrismMenuItemPrivate::NewItem(EPrismMenuItemKind::Heading, Text);
}

UPrismMenuItem* UPrismMenuItem::MakePrismMenuSeparator()
{
	return PrismMenuItemPrivate::NewItem(EPrismMenuItemKind::Separator, FText::GetEmpty());
}
