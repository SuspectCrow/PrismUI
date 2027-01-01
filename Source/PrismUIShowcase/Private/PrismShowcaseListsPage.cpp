#include "PrismShowcaseListsPage.h"

#include "PrismShowcaseScreen.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismReveal.h"
#include "Widgets/PrismScreenStack.h"
#include "Widgets/PrismTileView.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseListsPage)

void UPrismShowcaseListsPage::NativeConstruct()
{
	Super::NativeConstruct();
	if (ItemList->GetNumItems() == 0)
	{
		const TArray<UObject*> ListItems = UPrismShowcaseItem::MakeList(this, Items);
		const TArray<UObject*> TileItems = UPrismShowcaseItem::MakeList(this, Items);
		ItemList->SetListItems(ListItems);
		ItemTiles->SetListItems(TileItems);
	}
	// One is chosen, to show what that looks like. Every time: a list forgets it when its page is closed.
	ItemList->SetSelectedIndex(1);
	ItemTiles->SetSelectedIndex(2);
	DetailsButton->OnClicked().AddUObject(this, &ThisClass::HandleDetailsClicked);
	LastScreen = 0;
	Screens->OnDisplayedWidgetChanged().AddUObject(this, &ThisClass::HandleScreenShown);
	OpenScreen();
}

void UPrismShowcaseListsPage::NativeDestruct()
{
	DetailsButton->OnClicked().RemoveAll(this);
	Screens->OnDisplayedWidgetChanged().RemoveAll(this);
	// An open screen would keep Back and the focus while another page is shown.
	Screens->ClearWidgets();
	Super::NativeDestruct();
}

void UPrismShowcaseListsPage::HandleDetailsClicked()
{
	const bool bOpen = !Details->IsOpen();
	Details->SetOpen(bOpen);
	DetailsButton->SetLabelText(bOpen ? INVTEXT("Hide details") : INVTEXT("Show details"));
}

void UPrismShowcaseListsPage::OpenScreen()
{
	const int32 Number = Screens->GetNumWidgets() + 1;
	Screens->AddWidget<UPrismShowcaseScreen>(ScreenClass, [this, Number](UPrismShowcaseScreen& Screen)
	{
		Screen.SetNumber(Number);
		Screen.OnNext.BindUObject(this, &ThisClass::OpenScreen);
	});
}

void UPrismShowcaseListsPage::HandleScreenShown(UCommonActivatableWidget* Screen)
{
	const UPrismShowcaseScreen* Shown = Cast<UPrismShowcaseScreen>(Screen);
	if (Shown && Shown->GetNumber() == 1 && LastScreen > 1)
	{
		// The first screen takes no focus by itself, and the one that had it is gone.
		Shown->GetNextButton()->SetFocus();
	}
	LastScreen = Shown ? Shown->GetNumber() : 0;
}
