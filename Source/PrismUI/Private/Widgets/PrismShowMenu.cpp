#include "Widgets/PrismShowMenu.h"

#include "Components/Widget.h"
#include "GameFramework/PlayerController.h"
#include "Styles/PrismMenuStyle.h"
#include "Widgets/PrismMenu.h"

UPrismShowMenuAction* UPrismShowMenuAction::ShowPrismMenu(UObject* WorldContextObject, const TArray<UPrismMenuItem*>& Items, UWidget* ForWidget, UPrismMenuStyle* Style,
	FName StyleName, APlayerController* OwningPlayer)
{
	UPrismShowMenuAction* Action = NewObject<UPrismShowMenuAction>();
	Action->WorldContext = WorldContextObject;
	Action->Items = ObjectPtrWrap(Items);
	Action->ForWidget = ForWidget;
	Action->Style = Style;
	Action->StyleName = StyleName;
	Action->OwningPlayer = OwningPlayer;
	// Kept alive by the game instance until the menu closes, however long the player takes.
	Action->RegisterWithGameInstance(WorldContextObject);
	return Action;
}

void UPrismShowMenuAction::Activate()
{
	Menu = UPrismMenu::Show(WorldContext, ObjectPtrDecay(Items), ForWidget, /*bAtPointer*/ false, Style, StyleName, OwningPlayer);
	if (!Menu)
	{
		// Show has said why.
		OnCancelled.Broadcast(NAME_None, nullptr);
		SetReadyToDestroy();
		return;
	}
	Menu->OnItemChosen.AddDynamic(this, &UPrismShowMenuAction::HandleChosen);
	Menu->OnClosed.AddDynamic(this, &UPrismShowMenuAction::HandleClosed);
}

void UPrismShowMenuAction::HandleChosen(FName ItemId, UPrismMenuItem* Item)
{
	bChosen = true;
	OnChosen.Broadcast(ItemId, Item);
}

void UPrismShowMenuAction::HandleClosed()
{
	if (!bChosen)
	{
		OnCancelled.Broadcast(NAME_None, nullptr);
	}
	SetReadyToDestroy();
}
