#include "Widgets/PrismSelect.h"

#include "Blueprint/IUserListEntry.h"
#include "Blueprint/WidgetTree.h"
#include "Components/MenuAnchor.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTextScale.h"
#include "PrismUIModule.h"
#include "Styles/PrismDefaultStyles.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismSelectParts.h"

#define LOCTEXT_NAMESPACE "PrismUI"

UPrismSelect::UPrismSelect(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// CommonUI passes over a screen's Desired Focus that takes no focus itself. This one hands it to its header.
	SetIsFocusable(true);
}

bool UPrismSelect::Initialize()
{
	const bool bNative = PrismNativeTree::CreateIfNative(*this);
	if (bNative)
	{
		BuildDefaultWidgetTree();
	}
	const bool bInitializedNow = Super::Initialize();

	// A Blueprint of this class is usually made only to override Get Item Text, and its designer tree is empty.
	// The engine copies that tree in Super::Initialize, so the default content can only be added after it.
	if (bInitializedNow && !bNative && WidgetTree && !WidgetTree->RootWidget && !HasAnyFlags(RF_ClassDefaultObject))
	{
		BuildDefaultWidgetTree();
	}
	if (bInitializedNow && !HasAnyFlags(RF_ClassDefaultObject))
	{
		BindParts();
	}
	return bInitializedNow;
}

void UPrismSelect::BuildDefaultWidgetTree()
{
	UMenuAnchor* NewAnchor = WidgetTree->ConstructWidget<UPrismSelectAnchor>(UPrismSelectAnchor::StaticClass(), TEXT("Anchor"));
	NewAnchor->SetPlacement(MenuPlacement_ComboBox);

	UPrismSelectHeader* NewHeader = WidgetTree->ConstructWidget<UPrismSelectHeader>(UPrismSelectHeader::StaticClass(), TEXT("Header"));
	NewAnchor->SetContent(NewHeader);

	WidgetTree->RootWidget = NewAnchor;
	Anchor = NewAnchor;
	Header = NewHeader;
}

void UPrismSelect::BindParts()
{
	// The parts come from the tree built in code or, in a Blueprint, from the widgets named Anchor and Header in its
	// designer tree (bound by name). Either way they are told about this select here, once.
	if (Anchor)
	{
		Anchor->OnGetUserMenuContentEvent.BindDynamic(this, &UPrismSelect::HandleGetMenuContent);
		Anchor->OnMenuOpenChanged.AddUniqueDynamic(this, &UPrismSelect::HandleMenuOpenChanged);
	}
	if (Header)
	{
		Header->OnPressed().RemoveAll(this);
		Header->OnPressed().AddUObject(this, &UPrismSelect::HandleHeaderPressed);
		Header->OnClicked().RemoveAll(this);
		Header->OnClicked().AddUObject(this, &UPrismSelect::HandleHeaderClicked);
	}
}

void UPrismSelect::SetIsEnabled(bool bInIsEnabled)
{
	Super::SetIsEnabled(bInIsEnabled);
	SyncHeaderEnabled();
	if (!GetIsEnabled())
	{
		Close();
	}
}

void UPrismSelect::SyncHeaderEnabled()
{
	if (Header && Header->GetIsEnabled() != GetIsEnabled())
	{
		Header->SetIsEnabled(GetIsEnabled());
	}
}

void UPrismSelect::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ThemeBinding.SyncThemeOverride(ThemeOverride);
	SyncHeaderEnabled();

	// In the designer every edit comes through here, so the default options are rebuilt to show the edit.
	if (IsDesignTime())
	{
		Items.Reset();
		SelectedItems.Reset();
		bDefaultsApplied = false;
	}
	if (!bDefaultsApplied)
	{
		bDefaultsApplied = true;
		for (int32 Index = 0; Index < DefaultOptions.Num(); ++Index)
		{
			UPrismSelectOption* Option = AddOption(DefaultOptions[Index]);
			if (DefaultOptionTooltips.IsValidIndex(Index))
			{
				Option->Tooltip.Body = DefaultOptionTooltips[Index];
			}
		}
		if (Items.IsValidIndex(DefaultSelectedIndex))
		{
			SetSelectedIndex(DefaultSelectedIndex);
		}
	}
	RefreshStyle();
}

TSharedRef<SWidget> UPrismSelect::RebuildWidget()
{
	// Registered so a theme switch or an edited Style asset reaches the dropdown's panel and rows, which take their
	// look from this select rather than holding a copy that would go stale.
	ThemeBinding.Bind(this);
	return Super::RebuildWidget();
}

FReply UPrismSelect::NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent)
{
	const FReply Reply = Super::NativeOnFocusReceived(InGeometry, InFocusEvent);
	const TSharedPtr<SWidget> HeaderSlate = Header ? Header->GetCachedWidget() : nullptr;
	if (Reply.IsEventHandled() || !HeaderSlate.IsValid())
	{
		return Reply;
	}
	return FReply::Handled().SetUserFocus(HeaderSlate.ToSharedRef(), InFocusEvent.GetCause());
}

void UPrismSelect::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	ThemeBinding.Unbind();
}

//~ Appearance

const FPrismSelectLook& UPrismSelect::GetEffectiveLook() const
{
	if (Style)
	{
		return Style->Look;
	}
	const UPrismSelectStyle* Named = NamedStyle.Get<UPrismSelectStyle>();
	return Named ? Named->Look : Look;
}

void UPrismSelect::SetStyle(UPrismSelectStyle* InStyle)
{
	if (Style != InStyle)
	{
		Style = InStyle;
		RefreshStyle();
	}
}

void UPrismSelect::SetStyleName(FName InName)
{
	if (StyleName != InName)
	{
		StyleName = InName;
		RefreshStyle();
	}
}

void UPrismSelect::SetLook(const FPrismSelectLook& InLook)
{
	Look = InLook;
	RefreshStyle();
}

void UPrismSelect::SetThemeOverride(UPrismTheme* InTheme)
{
	if (ThemeOverride != InTheme)
	{
		ThemeOverride = InTheme;
		// The header, the dropdown and the rows resolve against the override too, so tell them all.
		FPrismThemeRegistry::BroadcastThemeChanged(this);
	}
}

void UPrismSelect::HandleThemeChanged()
{
	RefreshStyle();
}

void UPrismSelect::RefreshStyle()
{
	NamedStyle.Resolve(*this, Style, StyleName, PrismDefaultStyles::Get(*UPrismSelectStyle::StaticClass()), FPrismNamedStyle::IsUntouched(Look, GetDefault<UPrismSelect>()->Look));
	if (Header)
	{
		Header->HandleThemeChanged();
	}
	if (Menu)
	{
		Menu->ApplyLook(GetEffectiveLook());
		// The text size changes the rows' height too.
		RefreshMenu();
		Menu->RefreshEntries();
	}
	RefreshHeader();
}

//~ Items

UPrismSelectOption* UPrismSelect::AddOption(FText Label, FName Value)
{
	UPrismSelectOption* Option = NewObject<UPrismSelectOption>(this);
	Option->Label = Label;
	Option->Value = Value;
	AddItem(Option);
	return Option;
}

void UPrismSelect::AddItem(UObject* Item)
{
	if (Item && !Items.Contains(Item))
	{
		Items.Add(Item);
		RefreshMenu();
	}
}

void UPrismSelect::SetItems(const TArray<UObject*>& InItems)
{
	Items.Reset(InItems.Num());
	for (UObject* Item : InItems)
	{
		if (Item)
		{
			Items.AddUnique(Item);
		}
	}

	TArray<UObject*> Deselected;
	for (int32 Index = SelectedItems.Num() - 1; Index >= 0; --Index)
	{
		if (!Items.Contains(SelectedItems[Index]))
		{
			Deselected.Insert(SelectedItems[Index], 0);
			SelectedItems.RemoveAt(Index);
		}
	}
	RefreshMenu();
	FinishSelectionChange(Deselected, nullptr);
}

void UPrismSelect::RemoveItem(UObject* Item)
{
	if (Item && Items.Remove(Item) > 0)
	{
		TArray<UObject*> Deselected;
		if (SelectedItems.Remove(Item) > 0)
		{
			Deselected.Add(Item);
		}
		RefreshMenu();
		FinishSelectionChange(Deselected, nullptr);
	}
}

void UPrismSelect::ClearItems()
{
	SetItems(TArray<UObject*>());
}

UObject* UPrismSelect::GetItemAt(int32 Index) const
{
	return Items.IsValidIndex(Index) ? Items[Index].Get() : nullptr;
}

UPrismSelectOption* UPrismSelect::FindOption(FName Value) const
{
	for (UObject* Item : Items)
	{
		UPrismSelectOption* Option = Cast<UPrismSelectOption>(Item);
		if (Option && Option->Value == Value)
		{
			return Option;
		}
	}
	return nullptr;
}

FPrismTooltipContent UPrismSelect::GetItemTooltip_Implementation(UObject* Item) const
{
	const UPrismSelectOption* Option = Cast<UPrismSelectOption>(Item);
	return Option ? Option->Tooltip : FPrismTooltipContent();
}

FText UPrismSelect::GetItemText_Implementation(UObject* Item) const
{
	if (const UPrismSelectOption* Option = Cast<UPrismSelectOption>(Item))
	{
		return Option->Label;
	}
	return Item ? FText::FromString(Item->GetName()) : FText::GetEmpty();
}

//~ Selection

UObject* UPrismSelect::GetSelectedItem() const
{
	return SelectedItems.IsEmpty() ? nullptr : SelectedItems[0].Get();
}

TArray<UObject*> UPrismSelect::GetSelectedItems() const
{
	return TArray<UObject*>(SelectedItems);
}

int32 UPrismSelect::GetSelectedIndex() const
{
	const UObject* Selected = GetSelectedItem();
	return Selected ? Items.IndexOfByKey(Selected) : INDEX_NONE;
}

bool UPrismSelect::IsItemSelected(const UObject* Item) const
{
	return Item && SelectedItems.Contains(Item);
}

void UPrismSelect::SetSelectedItem(UObject* Item)
{
	if (!Item)
	{
		ClearSelection();
		return;
	}
	if (!Items.Contains(Item))
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[Select] SetSelectedItem Select=%s Item=%s Result=NotAnItem"), *GetName(), *Item->GetName());
		return;
	}

	const TArray<UObject*> Deselected = DeselectAllExcept(Item);
	UObject* NewlySelected = nullptr;
	if (!SelectedItems.Contains(Item))
	{
		SelectedItems.Add(Item);
		NewlySelected = Item;
	}
	FinishSelectionChange(Deselected, NewlySelected);
}

void UPrismSelect::SetSelectedIndex(int32 Index)
{
	SetSelectedItem(GetItemAt(Index));
}

void UPrismSelect::SetItemSelected(UObject* Item, bool bSelected)
{
	if (!Item || !Items.Contains(Item))
	{
		return;
	}

	if (bSelected)
	{
		if (SelectedItems.Contains(Item))
		{
			return;
		}
		const TArray<UObject*> Deselected = bMultiSelect ? TArray<UObject*>() : DeselectAllExcept(Item);
		SelectedItems.Add(Item);
		FinishSelectionChange(Deselected, Item);
	}
	else if (SelectedItems.Remove(Item) > 0)
	{
		FinishSelectionChange({ Item }, nullptr);
	}
}

void UPrismSelect::ClearSelection()
{
	FinishSelectionChange(DeselectAllExcept(nullptr), nullptr);
}

void UPrismSelect::ChooseItem(UObject* Item)
{
	if (!Item || !Items.Contains(Item))
	{
		return;
	}

	// The dropdown closing after a choice is part of the choice, so it makes no sound of its own.
	TGuardValue<bool> Choosing(bChoosing, true);
	const uint32 PlayedBefore = PrismSounds::GetPlayCount();
	if (bMultiSelect)
	{
		SetItemSelected(Item, !IsItemSelected(Item));
	}
	else
	{
		if (bAllowClear && IsItemSelected(Item))
		{
			ClearSelection();
		}
		else
		{
			SetSelectedItem(Item);
		}
		Close();
	}
	if (PrismSounds::GetPlayCount() == PlayedBefore)
	{
		PrismSounds::Play(*this, GetEffectiveLook().ChooseSound);
	}
}

TArray<UObject*> UPrismSelect::DeselectAllExcept(const UObject* Keep)
{
	TArray<UObject*> Deselected;
	for (int32 Index = 0; Index < SelectedItems.Num();)
	{
		if (SelectedItems[Index] != Keep)
		{
			Deselected.Add(SelectedItems[Index]);
			SelectedItems.RemoveAt(Index);
		}
		else
		{
			++Index;
		}
	}
	return Deselected;
}

void UPrismSelect::FinishSelectionChange(const TArray<UObject*>& Deselected, UObject* NewlySelected)
{
	if (Deselected.IsEmpty() && !NewlySelected)
	{
		// The same item can have a new index, when the items around it changed.
		SyncSelectedIndex();
		return;
	}

	// Views first, so a listener that reads the select sees it as it now is.
	RefreshHeader();
	if (Menu)
	{
		Menu->RefreshEntries();
	}
	SyncSelectedIndex();

	for (UObject* Item : Deselected)
	{
		OnSelectionChanged.Broadcast(Item, false);
	}
	if (NewlySelected)
	{
		OnSelectionChanged.Broadcast(NewlySelected, true);
	}
}

void UPrismSelect::SyncSelectedIndex()
{
	const int32 Current = GetSelectedIndex();
	if (SelectedIndex != Current)
	{
		SelectedIndex = Current;
		BroadcastFieldValueChanged(FFieldNotificationClassDescriptor::SelectedIndex);
	}
}

//~ Search

void UPrismSelect::SetSearchText(const FText& InSearchText)
{
	if (!SearchText.EqualTo(InSearchText))
	{
		SearchText = InSearchText;
		RefreshMenu();
	}
}

TArray<UObject*> UPrismSelect::GetFilteredItems() const
{
	TArray<UObject*> Filtered;
	Filtered.Reserve(Items.Num());
	for (UObject* Item : Items)
	{
		if (MatchesSearch(Item))
		{
			Filtered.Add(Item);
		}
	}
	return Filtered;
}

bool UPrismSelect::MatchesSearch(UObject* Item) const
{
	if (SearchText.IsEmpty())
	{
		return true;
	}
	return GetItemText(Item).ToString().Contains(SearchText.ToString(), ESearchCase::IgnoreCase);
}

//~ Dropdown

void UPrismSelect::Open()
{
	if (Anchor && !IsDesignTime())
	{
		Anchor->Open(/*bFocusMenu*/ true);
	}
}

void UPrismSelect::Close()
{
	if (Anchor)
	{
		Anchor->Close();
	}
}

bool UPrismSelect::IsOpen() const
{
	return Anchor && Anchor->IsOpen();
}

FText UPrismSelect::GetDisplayText() const
{
	if (SelectedItems.IsEmpty())
	{
		return Placeholder;
	}
	if (SelectedItems.Num() == 1)
	{
		return GetItemText(SelectedItems[0]);
	}

	TArray<FText> Texts;
	Texts.Reserve(SelectedItems.Num());
	for (UObject* Item : SelectedItems)
	{
		Texts.Add(GetItemText(Item));
	}
	return FText::Join(LOCTEXT("SelectJoin", ", "), Texts);
}

UPrismSelect* UPrismSelect::FindSelectForEntry(UUserWidget* Entry)
{
	if (!Entry || !Entry->Implements<UUserListEntry>())
	{
		return nullptr;
	}
	const UPrismSelectList* List = Cast<UPrismSelectList>(UUserListEntryLibrary::GetOwningListView(Entry));
	return List ? List->OwnerSelect.Get() : nullptr;
}

float UPrismSelect::GetEntryHeight() const
{
	return EntryHeight * FMath::Max(PrismTextScale::Get(), 1.f);
}

void UPrismSelect::RefreshHeader()
{
	if (Header)
	{
		Header->SetDisplayText(GetDisplayText(), SelectedItems.IsEmpty());
	}
}

void UPrismSelect::RefreshMenu()
{
	if (Menu)
	{
		Menu->SetItems(GetFilteredItems(), GetEntryHeight(), MaxListHeight);
	}
}

UUserWidget* UPrismSelect::HandleGetMenuContent()
{
	// Made fresh for each opening and dropped on closing: a closed select holds no rows.
	Menu = CreateWidget<UPrismSelectMenu>(this, UPrismSelectMenu::StaticClass());
	if (!Menu)
	{
		return nullptr;
	}
	Menu->Setup(this, EntryClass);
	SearchText = FText::GetEmpty();
	Menu->SetSearchVisible(bSearchable, SearchHint);
	if (Anchor)
	{
		// At least as wide as the header, the way a dropdown hangs from its field.
		Menu->SetMinWidth(static_cast<float>(Anchor->GetCachedGeometry().GetLocalSize().X));
	}
	RefreshMenu();
	return Menu;
}

void UPrismSelect::HandleMenuOpenChanged(bool bIsOpen)
{
	if (Header)
	{
		Header->SetOpen(bIsOpen);
	}
	if (bIsOpen)
	{
		// Before the rows, so the one that opens under the pointer adds nothing.
		PrismSounds::Play(*this, GetEffectiveLook().OpenSound);
		if (Menu)
		{
			Menu->PrepareForOpen(GetSelectedItem());
		}
	}
	else
	{
		if (!bChoosing)
		{
			PrismSounds::Play(*this, GetEffectiveLook().CloseSound);
		}
		Menu = nullptr;
		SearchText = FText::GetEmpty();
	}
	OnOpenChanged.Broadcast(bIsOpen);
}

void UPrismSelect::HandleHeaderPressed()
{
	// Pressing the header takes focus from the dropdown, and Slate closes a menu that loses focus: right after this, or
	// just before it for a menu in a window of its own. The anchor says no in both cases.
	bOpenWhenPressed = Anchor && !Anchor->ShouldOpenDueToClick();
}

void UPrismSelect::HandleHeaderClicked()
{
	const bool bClosedByThisPress = bOpenWhenPressed;
	bOpenWhenPressed = false;
	if (IsOpen())
	{
		Close();
	}
	else if (!bClosedByThisPress)
	{
		Open();
	}
}

#if WITH_EDITOR
const FText UPrismSelect::GetPaletteCategory()
{
	return LOCTEXT("PaletteCategory", "Prism UI");
}
#endif

#undef LOCTEXT_NAMESPACE
