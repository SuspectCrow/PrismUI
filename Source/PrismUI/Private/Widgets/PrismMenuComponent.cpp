#include "Widgets/PrismMenuComponent.h"

#include "Blueprint/UserWidget.h"
#include "Components/PanelWidget.h"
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
	OnMenuOpening.Broadcast(this);
	if (Items.IsEmpty())
	{
		// The game has nothing to offer for it now.
		return;
	}
	Menu = UPrismMenu::Show(Host, ObjectPtrDecay(Items), Host, bAtPointer, Style, StyleName);
	if (Menu)
	{
		Menu->OnItemChosen.AddDynamic(this, &UPrismMenuComponent::HandleChosen);
		Menu->OnClosed.AddDynamic(this, &UPrismMenuComponent::HandleClosed);
	}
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
