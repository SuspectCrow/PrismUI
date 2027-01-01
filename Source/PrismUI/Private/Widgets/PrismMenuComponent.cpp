#include "Widgets/PrismMenuComponent.h"

#include "Blueprint/IUserListEntry.h"
#include "Blueprint/UserWidget.h"
#include "Components/ListView.h"
#include "Components/PanelWidget.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/DataValidation.h"
#include "Styles/PrismMenuStyle.h"
#include "Widgets/PrismMenu.h"
#include "Widgets/PrismMenuInput.h"

#define LOCTEXT_NAMESPACE "PrismUI"

TSharedRef<SWidget> UPrismMenuComponent::RebuildWidgetWithContent(TSharedRef<SWidget> Content)
{
	const UWidget* Host = GetOwner().Get();
	if (Host && !Host->IsDesignTime())
	{
		PrismMenuInput::Mark(*Content, *this);
	}
	return Content;
}

void UPrismMenuComponent::OnConstruct()
{
	Super::OnConstruct();
	const UWidget* Host = GetOwner().Get();
	if (!bListening && Host && !Host->IsDesignTime())
	{
		bListening = true;
		PrismMenuInput::AddListener();
	}
}

void UPrismMenuComponent::OnDestruct()
{
	CloseMenu();
	if (bListening)
	{
		bListening = false;
		PrismMenuInput::RemoveListener();
	}
	Super::OnDestruct();
}

void UPrismMenuComponent::SetItems(const TArray<UPrismMenuItem*>& InItems)
{
	Items = ObjectPtrWrap(InItems);
}

void UPrismMenuComponent::OpenMenu()
{
	Open(/*bAtPointer*/ false);
}

void UPrismMenuComponent::OpenMenuAtPointer()
{
	Open(/*bAtPointer*/ true);
}

void UPrismMenuComponent::Open(bool bAtPointer)
{
	UWidget* Host = GetOwner().Get();
	if (!Host)
	{
		return;
	}
	CloseMenu();
	UWidget& Around = FindListItem(*Host, bAtPointer);
	OnMenuOpening.Broadcast(this);
	if (Items.IsEmpty())
	{
		// The game has nothing to offer for it now.
		return;
	}
	Menu = UPrismMenu::Show(Host, ObjectPtrDecay(Items), &Around, bAtPointer, Style, StyleName);
	if (Menu)
	{
		Menu->OnItemChosen.AddDynamic(this, &UPrismMenuComponent::HandleChosen);
		Menu->OnClosed.AddDynamic(this, &UPrismMenuComponent::HandleClosed);
	}
}

UWidget& UPrismMenuComponent::FindListItem(UWidget& Host, bool bAtPointer)
{
	ListItem = nullptr;
	UListView* List = Cast<UListView>(&Host);
	if (!List)
	{
		return Host;
	}
	if (!bAtPointer)
	{
		ListItem = List->GetSelectedItem();
		UUserWidget* Entry = List->GetEntryWidgetFromItem(ListItem);
		return Entry ? static_cast<UWidget&>(*Entry) : Host;
	}
	const FVector2D Pointer = FSlateApplication::Get().GetCursorPos();
	for (UUserWidget* Entry : List->GetDisplayedEntryWidgets())
	{
		if (Entry && Entry->GetCachedGeometry().IsUnderLocation(Pointer))
		{
			ListItem = List->GetListObjectFromEntry(*Entry);
			const IUserListEntry* ListEntry = Cast<IUserListEntry>(Entry);
			if (ListItem && !(ListEntry && ListEntry->IsListItemSelected()))
			{
				// The click is the menu's, so the list does not see it.
				List->SetSelectedItem(ListItem);
			}
			return *Entry;
		}
	}
	return Host;
}

void UPrismMenuComponent::CloseMenu()
{
	if (Menu)
	{
		Menu->Close();
	}
}

bool UPrismMenuComponent::IsMenuOpen() const
{
	return Menu && Menu->IsOpen();
}

void UPrismMenuComponent::HandleChosen(FName ItemId, UPrismMenuItem* Item)
{
	OnItemChosen.Broadcast(ItemId, Item);
}

void UPrismMenuComponent::HandleClosed()
{
	Menu = nullptr;
	OnMenuClosed.Broadcast();
}

#if WITH_EDITOR
EDataValidationResult UPrismMenuComponent::IsDataValidForOwner(const UWidget* OwnerWidget, FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValidForOwner(OwnerWidget, Context);
	const ESlateVisibility Visibility = OwnerWidget ? OwnerWidget->GetVisibility() : ESlateVisibility::Visible;
	// A panel or a user widget notices the pointer through what is inside it.
	const bool bHasInside = OwnerWidget && (OwnerWidget->IsA<UPanelWidget>() || OwnerWidget->IsA<UUserWidget>());
	if (Visibility == ESlateVisibility::HitTestInvisible || (Visibility == ESlateVisibility::SelfHitTestInvisible && !bHasInside))
	{
		Context.AddWarning(FText::Format(LOCTEXT("MenuNeedsPointer", "{0} has a Prism Menu but does not notice the pointer: set its Visibility to Visible."), FText::FromString(OwnerWidget->GetName())));
	}
	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
