#include "Widgets/PrismSelectParts.h"

#include "Blueprint/WidgetTree.h"
#include "CommonInputSubsystem.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SPrismTextInput.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTextInput.h"
#include "Widgets/PrismTooltipPresenter.h"

namespace PrismSelectPartsPrivate
{
	/** The design used where no select is there to give one: a part made on its own, as in tests. */
	const FPrismSelectLook& GetDefaultLook()
	{
		static const FPrismSelectLook Look;
		return Look;
	}

	/** The design of a part: its select's look, or the default one. */
	const FPrismSelectLook& GetLookFor(const UPrismSelect* Select)
	{
		return Select ? Select->GetEffectiveLook() : GetDefaultLook();
	}
}

//~ UPrismSelectAnchor

UPrismSelectAnchor::UPrismSelectAnchor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InitShowMenuBackground(false);
}

//~ UPrismSelectList

UPrismSelectList::UPrismSelectList(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// The dropdown shows its bar only while the rows do not all fit; its rows never need one that hides itself.
	BarVisibility = EPrismScrollBarVisibility::WhenNeeded;
	bShowEdgeShadows = false;
	bRightStickScroll = false;
	bEnableScrollAnimation = false;
	// The dropdown's highlight is the list's selection, so moving it selects; the select chooses only on accept.
	bSelectItemOnNavigation = true;
	// The select moves the focus into its dropdown itself.
	bReturnFocusToSelection = false;
}

//~ UPrismSelectEntry

bool UPrismSelectEntry::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismSelectEntry::BuildDefaultWidgetTree()
{
	using namespace PrismSelectPartsPrivate;

	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UPrismText* NewLabel = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Label"));
	UPrismIndicator* NewCheckMark = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("CheckMark"));

	NewLabel->SetColorMode(EPrismTextColorMode::Inherit);
	NewCheckMark->SetKind(EPrismIndicatorKind::Check);

	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(NewLabel))
	{
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* MarkSlot = Row->AddChildToHorizontalBox(NewCheckMark))
	{
		MarkSlot->SetVerticalAlignment(VAlign_Center);
	}
	NewBackground->SetContent(Row);

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	Label = NewLabel;
	CheckMark = NewCheckMark;

	bBuiltInTree = true;
	ApplySelectLook();
}

void UPrismSelectEntry::ApplySelectLook()
{
	if (!bBuiltInTree)
	{
		return;
	}
	const FPrismSelectLook& SelectLook = PrismSelectPartsPrivate::GetLookFor(UPrismSelect::FindSelectForEntry(this));
	if (Background)
	{
		Background->SetLook(SelectLook.Entry);
		Background->SetContentPadding(SelectLook.EntryPadding, SelectLook.EntryPaddingTokens);
	}
	if (Label)
	{
		Label->SetTypography(SelectLook.EntryTypography);
	}
	if (UHorizontalBoxSlot* MarkSlot = CheckMark ? Cast<UHorizontalBoxSlot>(CheckMark->Slot) : nullptr)
	{
		MarkSlot->SetPadding(FMargin(SelectLook.MarkSpacing, 0.f, 0.f, 0.f));
	}
}

void UPrismSelectEntry::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);
	Item = ListItemObject;
	// Rows are built before they join a list, so the select's look can only be taken once the list hands them an item.
	ApplySelectLook();
	RefreshFromSelect();
}

void UPrismSelectEntry::NativeOnItemSelectionChanged(bool bIsSelected)
{
	IUserObjectListEntry::NativeOnItemSelectionChanged(bIsSelected);
	bHighlighted = bIsSelected;
	UpdateStates(/*bAnimate*/ true);
	UpdateTooltip();
}

void UPrismSelectEntry::NativeOnEntryReleased()
{
	IUserObjectListEntry::NativeOnEntryReleased();
	// Back in the list's pool, for another item later.
	bHighlighted = false;
	UpdateTooltip();
}

void UPrismSelectEntry::ReleaseSlateResources(bool bReleaseChildren)
{
	if (TooltipPresenter)
	{
		TooltipPresenter->Release();
	}
	Super::ReleaseSlateResources(bReleaseChildren);
}

void UPrismSelectEntry::UpdateTooltip()
{
	const UPrismSelect* Select = UPrismSelect::FindSelectForEntry(this);
	const UPrismSelectMenu* Menu = Select ? Select->GetMenu() : nullptr;
	const TSharedPtr<SWidget> MySlate = GetCachedWidget();
	FPrismTooltipSettings Settings;
	if (bHighlighted && Menu && MySlate && Item.IsValid())
	{
		Settings.Content = Select->GetItemTooltip(Item.Get());
	}
	if (Settings.Content.IsEmpty())
	{
		if (TooltipPresenter)
		{
			TooltipPresenter->SetHovered(false);
			TooltipPresenter->SetFocus(false, EFocusCause::Cleared);
		}
		return;
	}

	const FPrismSelectLook& SelectLook = Select->GetEffectiveLook();
	Settings.TooltipClass = SelectLook.TooltipClass;
	Settings.Style = SelectLook.TooltipStyle;
	Settings.StyleName = SelectLook.TooltipStyleName;
	Settings.Alignment = SelectLook.TooltipAlignment;
	// Under the pointer it would lie behind the dropdown, which is drawn over everything on the screen.
	Settings.Placement = SelectLook.TooltipPlacement == EPrismTooltipPlacement::Cursor ? EPrismTooltipPlacement::Right : SelectLook.TooltipPlacement;
	Settings.Offset = SelectLook.TooltipOffset;
	Settings.ShowDelay = SelectLook.TooltipDelay;
	if (!TooltipPresenter)
	{
		TooltipPresenter = NewObject<UPrismTooltipPresenter>(this, NAME_None, RF_Transient);
	}
	TooltipPresenter->Attach(*this, MySlate.ToSharedRef());
	TooltipPresenter->SetKeepClearOf(Menu->GetCachedWidget());
	TooltipPresenter->SetSettings(Settings);
	// Highlighted by the pointer it is a hover. Else it is what focus is elsewhere: shown for the keys and a gamepad,
	// not to a mouse user whose dropdown just opened with the selected row highlighted.
	if (Menu->GetHighlightCause() == EFocusCause::Mouse)
	{
		TooltipPresenter->SetHovered(true);
	}
	else
	{
		TooltipPresenter->SetFocus(true, Menu->GetHighlightCause());
	}
}

void UPrismSelectEntry::RefreshFromSelect()
{
	const UPrismSelect* Select = UPrismSelect::FindSelectForEntry(this);
	UObject* CurrentItem = Item.Get();
	bChosen = Select && Select->IsItemSelected(CurrentItem);

	if (Label)
	{
		Label->SetText(Select ? Select->GetItemText(CurrentItem) : FText::GetEmpty());
	}
	if (CheckMark)
	{
		// With one choice the mark only says which; with several, every row shows its box so it reads as a list
		// of check boxes. Hidden rather than collapsed, so the text column has the same width in every row.
		const bool bShowMark = bChosen || (Select && Select->IsMultiSelect());
		CheckMark->SetVisibility(bShowMark ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
	if (Background && Select)
	{
		FPrismSizeConstraints Constraints = Background->GetSizeConstraints();
		Constraints.bOverrideHeight = true;
		Constraints.Height = Select->GetEntryHeight();
		Background->SetSizeConstraints(Constraints);
	}
	UpdateStates(/*bAnimate*/ false);
}

void UPrismSelectEntry::NativeOnMouseEnter(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseEnter(InGeometry, InMouseEvent);
	// The pointer moves the same highlight the keys move, so the dropdown never shows two "current" rows.
	const UPrismSelect* Select = UPrismSelect::FindSelectForEntry(this);
	if (UPrismSelectMenu* Menu = Select ? Select->GetMenu() : nullptr)
	{
		Menu->HighlightUnderPointer(Item.Get(), FVector2D(InMouseEvent.GetScreenSpacePosition()));
	}
}

FReply UPrismSelectEntry::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// A resting pointer did not take the highlight when the row came under it; it does once it moves.
	const UPrismSelect* Select = UPrismSelect::FindSelectForEntry(this);
	if (UPrismSelectMenu* Menu = Select ? Select->GetMenu() : nullptr)
	{
		Menu->HighlightUnderPointer(Item.Get(), FVector2D(InMouseEvent.GetScreenSpacePosition()));
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UPrismSelectEntry::NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent)
{
	// The engine's rows always accept focus. Focus on a row would be a second cursor beside the highlight, and Enter
	// would act on one while the ring showed the other, so focus goes back to the widget that reads the keys.
	const UPrismSelect* Select = UPrismSelect::FindSelectForEntry(this);
	const UPrismSelectMenu* Menu = Select ? Select->GetMenu() : nullptr;
	const UWidget* KeyTarget = Menu ? Menu->GetKeyTarget() : nullptr;
	const TSharedPtr<SWidget> KeyTargetSlate = KeyTarget ? KeyTarget->GetCachedWidget() : nullptr;
	if (KeyTargetSlate.IsValid())
	{
		return FReply::Handled().SetUserFocus(KeyTargetSlate.ToSharedRef(), InFocusEvent.GetCause());
	}
	return Super::NativeOnFocusReceived(InGeometry, InFocusEvent);
}

void UPrismSelectEntry::UpdateStates(bool bAnimate)
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (bHighlighted)
	{
		EnumAddFlags(States, EPrismWidgetState::Hovered);
	}
	if (bChosen)
	{
		EnumAddFlags(States, EPrismWidgetState::Selected);
	}
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
	if (CheckMark)
	{
		CheckMark->SetStateFlags(bChosen ? EPrismWidgetState::Selected : EPrismWidgetState::None, bAnimate);
	}
}

//~ UPrismSelectMenu

bool UPrismSelectMenu::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		BuildDefaultWidgetTree();
	}
	return Super::Initialize();
}

void UPrismSelectMenu::BuildDefaultWidgetTree()
{
	UPrismShape* NewPanel = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Panel"));
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Column"));
	UPrismTextInput* NewSearch = WidgetTree->ConstructWidget<UPrismTextInput>(UPrismTextInput::StaticClass(), TEXT("Search"));
	USizeBox* NewListBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ListBox"));
	UPrismSelectList* NewList = WidgetTree->ConstructWidget<UPrismSelectList>(UPrismSelectList::StaticClass(), TEXT("List"));

	NewSearch->SetVisibility(ESlateVisibility::Collapsed);
	NewSearch->OnTextChanged.AddDynamic(this, &UPrismSelectMenu::HandleSearchChanged);
	// The list's own selection is the highlight that keyboard and gamepad move; the select's choice is separate.
	NewList->SetSelectionMode(ESelectionMode::Single);
	NewList->OnItemClicked().AddUObject(this, &UPrismSelectMenu::HandleItemClicked);
	NewListBox->SetContent(NewList);

	Column->AddChildToVerticalBox(NewSearch);
	Column->AddChildToVerticalBox(NewListBox);
	NewPanel->SetContent(Column);

	WidgetTree->RootWidget = NewPanel;
	Panel = NewPanel;
	Search = NewSearch;
	ListBox = NewListBox;
	List = NewList;

	ApplyLook(PrismSelectPartsPrivate::GetDefaultLook());
}

void UPrismSelectMenu::ApplyLook(const FPrismSelectLook& InLook)
{
	if (Panel)
	{
		Panel->SetAppearance(InLook.Panel);
		Panel->SetContentPadding(InLook.PanelPadding, InLook.PanelPaddingTokens);
	}
	if (UVerticalBoxSlot* SearchSlot = Search ? Cast<UVerticalBoxSlot>(Search->Slot) : nullptr)
	{
		SearchSlot->SetPadding(FMargin(0.f, 0.f, 0.f, InLook.SearchSpacing));
	}
	if (List)
	{
		List->SetLook(InLook.ScrollStyle ? InLook.ScrollStyle->Look : GetDefault<UPrismScrollStyle>()->Look);
		for (UUserWidget* EntryWidget : List->GetDisplayedEntryWidgets())
		{
			if (UPrismSelectEntry* Entry = Cast<UPrismSelectEntry>(EntryWidget))
			{
				Entry->ApplySelectLook();
			}
		}
	}
}

TSharedRef<SWidget> UPrismSelectMenu::RebuildWidget()
{
#if WITH_EDITOR
	// In editor builds the engine's list shows an error text instead of the list when its entry class is not a
	// Blueprint (its RebuildWidget is final), but it skips that check for cooked classes. The built-in row is a C++
	// class and works like any other, so while this tree, and the list in it, is built the check is skipped the same
	// way. Rows are generated later and do not look at the flag.
	UClass* EntryClass = List ? List->GetEntryWidgetClass().Get() : nullptr;
	if (EntryClass && !EntryClass->ClassGeneratedBy)
	{
		TGuardValue<bool> SkipBlueprintCheck(EntryClass->bCooked, true);
		return Super::RebuildWidget();
	}
#endif
	return Super::RebuildWidget();
}

void UPrismSelectMenu::Setup(UPrismSelect* InOwner, TSubclassOf<UUserWidget> InEntryClass)
{
	OwnerSelect = InOwner;
	if (List)
	{
		List->OwnerSelect = InOwner;
		List->SetEntryClass(InEntryClass ? InEntryClass : TSubclassOf<UUserWidget>(UPrismSelectEntry::StaticClass()));
	}
	ApplyLook(PrismSelectPartsPrivate::GetLookFor(InOwner));
}

void UPrismSelectMenu::SetItems(const TArray<UObject*>& InItems, float EntryHeight, float MaxListHeight)
{
	if (!List)
	{
		return;
	}
	UObject* Highlighted = List->GetSelectedItem();
	List->SetListItems(InItems);
	const float ListHeight = FMath::Min(InItems.Num() * EntryHeight, MaxListHeight);
	VisibleRows = EntryHeight > 0.f ? ListHeight / EntryHeight : 0.f;
	if (ListBox)
	{
		ListBox->SetHeightOverride(ListHeight);
	}

	// The highlight stays on its item while the search narrows the list, and moves to the first one when its item
	// is filtered out, so Enter always has something to choose.
	UObject* ToHighlight = InItems.Contains(Highlighted) ? Highlighted : (InItems.IsEmpty() ? nullptr : InItems[0]);
	HighlightCause = EFocusCause::SetDirectly;
	if (ToHighlight)
	{
		List->SetSelectedItem(ToHighlight);
	}
	else
	{
		List->ClearSelection();
	}
}

void UPrismSelectMenu::SetSearchVisible(bool bVisible, const FText& HintText)
{
	if (Search)
	{
		Search->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		Search->SetHintText(HintText);
	}
}

void UPrismSelectMenu::SetMinWidth(float InMinWidth)
{
	if (Panel)
	{
		FPrismSizeConstraints Constraints = Panel->GetSizeConstraints();
		Constraints.bOverrideMinWidth = InMinWidth > 0.f;
		Constraints.MinWidth = InMinWidth;
		Panel->SetSizeConstraints(Constraints);
	}
}

void UPrismSelectMenu::ClearSearch()
{
	if (Search)
	{
		Search->SetText(FText::GetEmpty());
	}
}

void UPrismSelectMenu::PrepareForOpen(UObject* ItemToHighlight)
{
	if (!List)
	{
		return;
	}
	const TArray<UObject*>& Items = List->GetListItems();
	UObject* ToHighlight = Items.Contains(ItemToHighlight) ? ItemToHighlight : (Items.IsEmpty() ? nullptr : Items[0]);
	HighlightCause = EFocusCause::SetDirectly;
	if (ToHighlight)
	{
		List->SetSelectedItem(ToHighlight);
		List->ScrollIndexIntoView(List->GetIndexForItem(ToHighlight));
	}

	// With a search field people start typing at once; without one the list takes the keys.
	if (UWidget* KeyTarget = GetKeyTarget())
	{
		KeyTarget->SetFocus();
	}
}

void UPrismSelectMenu::RefreshEntries()
{
	if (!List)
	{
		return;
	}
	for (UUserWidget* EntryWidget : List->GetDisplayedEntryWidgets())
	{
		if (UPrismSelectEntry* Entry = Cast<UPrismSelectEntry>(EntryWidget))
		{
			Entry->RefreshFromSelect();
		}
	}
}

void UPrismSelectMenu::HighlightUnderPointer(UObject* Item, FVector2D PointerPosition)
{
	const bool bMoved = !PointerPosition.Equals(LastPointerPosition, 0.5);
	LastPointerPosition = PointerPosition;
	if (bMoved || HighlightCause == EFocusCause::Mouse)
	{
		HighlightItem(Item);
	}
}

void UPrismSelectMenu::HighlightItem(UObject* Item)
{
	if (List && Item && List->GetIndexForItem(Item) != INDEX_NONE && List->GetSelectedItem() != Item)
	{
		HighlightCause = EFocusCause::Mouse;
		List->SetSelectedItem(Item);
		PlayHighlightSound();
	}
}

void UPrismSelectMenu::PlayHighlightSound()
{
	if (const UPrismSelect* Owner = OwnerSelect.Get())
	{
		PrismSounds::PlayHover(*Owner, Owner->GetEffectiveLook().HighlightSound);
	}
}

UWidget* UPrismSelectMenu::GetKeyTarget() const
{
	if (Search && Search->GetVisibility() != ESlateVisibility::Collapsed)
	{
		return Search;
	}
	return List;
}

void UPrismSelectMenu::MoveHighlight(int32 Direction, bool bWrap)
{
	if (!List || List->GetNumItems() == 0)
	{
		return;
	}
	const int32 Count = List->GetNumItems();
	const int32 Current = List->GetIndexForItem(List->GetSelectedItem());
	int32 Next = 0;
	if (Current != INDEX_NONE)
	{
		Next = bWrap ? (Current + Direction + Count) % Count : FMath::Clamp(Current + Direction, 0, Count - 1);
	}
	HighlightCause = EFocusCause::Navigation;
	List->SetSelectedIndex(Next);
	ScrollRowIntoView(Next);
	if (Next != Current)
	{
		PlayHighlightSound();
	}
}

void UPrismSelectMenu::ScrollRowIntoView(int32 Index)
{
	if (!List || VisibleRows <= 0.f)
	{
		return;
	}
	// The list's scroll offset counts rows: offset 2.5 shows rows from the middle of the third one.
	const float Offset = List->GetScrollOffset();
	const float MaxOffset = FMath::Max(0.f, static_cast<float>(List->GetNumItems()) - VisibleRows);
	float NewOffset = Offset;
	if (Index < Offset)
	{
		NewOffset = static_cast<float>(Index);
	}
	else if (Index + 1 > Offset + VisibleRows)
	{
		NewOffset = static_cast<float>(Index + 1) - VisibleRows;
	}
	NewOffset = FMath::Clamp(NewOffset, 0.f, MaxOffset);
	if (!FMath::IsNearlyEqual(NewOffset, Offset))
	{
		List->SetScrollOffset(NewOffset);
	}
}

void UPrismSelectMenu::AcceptHighlighted()
{
	UPrismSelect* Owner = OwnerSelect.Get();
	UObject* Highlighted = List ? List->GetSelectedItem() : nullptr;
	if (!Owner || !Highlighted)
	{
		return;
	}
	Owner->ChooseItem(Highlighted);
	if (!Owner->IsOpen())
	{
		if (UPrismSelectHeader* OwnerHeader = Owner->GetHeader())
		{
			OwnerHeader->SetFocus();
		}
	}
}

void UPrismSelectMenu::CloseAndRefocusHeader()
{
	if (UPrismSelect* Owner = OwnerSelect.Get())
	{
		Owner->Close();
		if (UPrismSelectHeader* OwnerHeader = Owner->GetHeader())
		{
			OwnerHeader->SetFocus();
		}
	}
}

FReply UPrismSelectMenu::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// Handled before the search field or the list sees the key, so the same keys work wherever focus is inside.
	const FSlateApplication& SlateApp = FSlateApplication::Get();
	const EUINavigation Direction = SlateApp.GetNavigationDirectionFromKey(InKeyEvent);
	if (Direction == EUINavigation::Up || Direction == EUINavigation::Down)
	{
		MoveHighlight(Direction == EUINavigation::Up ? -1 : 1);
		return FReply::Handled();
	}
	// Tab would move focus to the rows one by one and then out of the open dropdown; here it moves the highlight
	// like Down (Shift+Tab like Up) and goes round at the ends. Checked by key, because a navigation config may turn
	// Tab navigation off.
	if (InKeyEvent.GetKey() == EKeys::Tab)
	{
		MoveHighlight(InKeyEvent.IsShiftDown() ? -1 : 1, /*bWrap*/ true);
		return FReply::Handled();
	}

	UPrismSelect* Owner = OwnerSelect.Get();
	const EUINavigationAction Action = SlateApp.GetNavigationActionFromKey(InKeyEvent);
	// Space is an accept key too, but in the search field it is a character.
	const bool bTyping = Search && Search->GetSlateTextInput().IsValid() && Search->GetSlateTextInput()->IsTextFocused();
	if (Owner && Action == EUINavigationAction::Accept && !(bTyping && InKeyEvent.GetKey() == EKeys::SpaceBar))
	{
		AcceptHighlighted();
		return FReply::Handled();
	}
	if (Owner && Action == EUINavigationAction::Back)
	{
		CloseAndRefocusHeader();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply UPrismSelectMenu::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// CommonUI sends the gamepad's accept button as a click at the focused widget's centre, before key handling.
	// Here that is the search field or the middle of the list, not the highlighted row, so it is taken as accept.
	const UCommonInputSubsystem* Input = UCommonInputSubsystem::Get(GetOwningLocalPlayer());
	if (Input && Input->GetIsGamepadSimulatedClick())
	{
		AcceptHighlighted();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

void UPrismSelectMenu::HandleItemClicked(UObject* ClickedItem)
{
	if (UPrismSelect* Owner = OwnerSelect.Get())
	{
		Owner->ChooseItem(ClickedItem);
	}
}

void UPrismSelectMenu::HandleSearchChanged(const FText& NewText)
{
	if (UPrismSelect* Owner = OwnerSelect.Get())
	{
		Owner->SetSearchText(NewText);
	}
}

//~ UPrismSelectHeader

UPrismSelectHeader::UPrismSelectHeader(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// A click opens or closes the dropdown, and that has the sound.
	Sounds.Click = NAME_None;
}

void UPrismSelectHeader::BuildDefaultWidgetTree()
{
	UPrismStateShape* NewBackground = WidgetTree->ConstructWidget<UPrismStateShape>(UPrismStateShape::StaticClass(), TEXT("Background"));
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Row"));
	UPrismText* NewLabel = WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass(), TEXT("Label"));
	UPrismIndicator* NewArrow = WidgetTree->ConstructWidget<UPrismIndicator>(UPrismIndicator::StaticClass(), TEXT("Arrow"));
	UPrismIcon* NewArrowIcon = WidgetTree->ConstructWidget<UPrismIcon>(UPrismIcon::StaticClass(), TEXT("ArrowIcon"));

	NewLabel->SetColorMode(EPrismTextColorMode::Inherit);
	NewArrow->SetKind(EPrismIndicatorKind::Chevron);
	NewArrowIcon->SetVisibility(ESlateVisibility::Collapsed);

	if (UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(NewLabel))
	{
		LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		LabelSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* ArrowSlot = Row->AddChildToHorizontalBox(NewArrow))
	{
		ArrowSlot->SetVerticalAlignment(VAlign_Center);
	}
	if (UHorizontalBoxSlot* IconSlot = Row->AddChildToHorizontalBox(NewArrowIcon))
	{
		IconSlot->SetVerticalAlignment(VAlign_Center);
	}
	NewBackground->SetContentAlignment(HAlign_Fill, VAlign_Center);
	NewBackground->SetContent(Row);

	WidgetTree->RootWidget = NewBackground;
	Background = NewBackground;
	Label = NewLabel;
	Arrow = NewArrow;
	ArrowIcon = NewArrowIcon;
}

void UPrismSelectHeader::RefreshStyle()
{
	const FPrismSelectLook& SelectLook = GetSelectLook();
	if (Background)
	{
		Background->SetLook(SelectLook.Header);
		Background->SetContentPadding(SelectLook.HeaderPadding, SelectLook.HeaderPaddingTokens);

		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(this);
		FPrismSizeConstraints Constraints = Background->GetSizeConstraints();
		Constraints.bOverrideMinHeight = true;
		Constraints.MinHeight = SelectLook.HeaderMinHeight.Resolve(Theme);
		Background->SetSizeConstraints(Constraints);
	}
	if (Label)
	{
		Label->SetTypography(SelectLook.HeaderTypography);
	}
	for (const UWidget* Each : { static_cast<const UWidget*>(Arrow), static_cast<const UWidget*>(ArrowIcon) })
	{
		if (UHorizontalBoxSlot* ArrowSlot = Each ? Cast<UHorizontalBoxSlot>(Each->Slot) : nullptr)
		{
			ArrowSlot->SetPadding(FMargin(SelectLook.MarkSpacing, 0.f, 0.f, 0.f));
		}
	}
	if (Arrow && ArrowIcon)
	{
		const bool bUseIcon = !SelectLook.ArrowIcon.IsNone();
		Arrow->SetVisibility(bUseIcon ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		ArrowIcon->SetVisibility(bUseIcon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		ArrowIcon->SetIcon(SelectLook.ArrowIcon);
		ArrowIcon->SetSize(SelectLook.ArrowIconSize);
		TurnArrowIcon(/*bAnimate*/ false);
	}
}

void UPrismSelectHeader::TurnArrowIcon(bool bAnimate)
{
	const FPrismSelectLook& SelectLook = GetSelectLook();
	const float Target = bOpen && SelectLook.bTurnArrowIcon ? 180.f : 0.f;
	if (!ArrowIcon || (bAnimate && Target == ArrowTo))
	{
		return;
	}
	ArrowTo = Target;
	ArrowFrom = ArrowAngle;
	ArrowElapsed = 0.f;
	SelectLook.Header.Transition.Resolve(FPrismThemeRegistry::ResolveTheme(this), ArrowMotion);
	const TSharedPtr<SWidget> MySlate = GetCachedWidget();
	if (!bAnimate || !MySlate || ArrowMotion.IsInstant() || SelectLook.ArrowIcon.IsNone())
	{
		ArrowAngle = ArrowTo;
		ArrowIcon->SetRenderTransformAngle(ArrowAngle);
	}
	else if (!ArrowTimer.IsValid())
	{
		ArrowTimer = MySlate->RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateWeakLambda(this, [this](double, float DeltaTime)
		{
			AdvanceArrowTurn(DeltaTime);
			return ArrowAngle == ArrowTo ? EActiveTimerReturnType::Stop : EActiveTimerReturnType::Continue;
		}));
	}
}

void UPrismSelectHeader::AdvanceArrowTurn(float DeltaSeconds)
{
	if (ArrowIcon && ArrowAngle != ArrowTo)
	{
		ArrowElapsed += DeltaSeconds;
		ArrowAngle = ArrowMotion.IsFinished(ArrowElapsed) ? ArrowTo : FMath::Lerp(ArrowFrom, ArrowTo, ArrowMotion.Evaluate(ArrowElapsed));
		ArrowIcon->SetRenderTransformAngle(ArrowAngle);
	}
}

const FPrismSelectLook& UPrismSelectHeader::GetSelectLook() const
{
	// The header lives in its select's widget tree, so the select is its outer.
	return PrismSelectPartsPrivate::GetLookFor(GetTypedOuter<UPrismSelect>());
}

void UPrismSelectHeader::ApplyStates(EPrismWidgetState States, bool bAnimate)
{
	if (Background)
	{
		Background->SetStateFlags(States, bAnimate);
	}
	if (Arrow)
	{
		// The arrow's Selected state turns it to point up: it shows "open", whatever else the header shows.
		EPrismWidgetState ArrowStates = States;
		EnumRemoveFlags(ArrowStates, EPrismWidgetState::Selected);
		if (bOpen)
		{
			EnumAddFlags(ArrowStates, EPrismWidgetState::Selected);
		}
		Arrow->SetStateFlags(ArrowStates, bAnimate);
	}
	ApplyLabelColor();
}

void UPrismSelectHeader::SetDisplayText(const FText& InText, bool bIsPlaceholder)
{
	bPlaceholder = bIsPlaceholder;
	if (Label)
	{
		Label->SetText(InText);
		ApplyLabelColor();
	}
}

void UPrismSelectHeader::ApplyLabelColor()
{
	if (!Label)
	{
		return;
	}
	const FPrismSelectLook& SelectLook = GetSelectLook();
	const bool bDisabledColor = !GetIsEnabled() && SelectLook.Header.Disabled.bOverrideContentColor;
	if (bPlaceholder && !bDisabledColor)
	{
		Label->SetTextColor(SelectLook.PlaceholderColor);
	}
	else
	{
		Label->SetColorMode(EPrismTextColorMode::Inherit);
	}
}

void UPrismSelectHeader::SetOpen(bool bInOpen)
{
	if (bOpen != bInOpen)
	{
		bOpen = bInOpen;
		UpdateStates(/*bAnimate*/ true);
		TurnArrowIcon(/*bAnimate*/ true);
	}
}
