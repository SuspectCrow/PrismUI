#include "Themes/SPrismNamePicker.h"

#include "Core/PrismTheme.h"
#include "InputCoreTypes.h"
#include "PrismEditorStyle.h"
#include "Themes/PrismThemeTokens.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismNamePickerPrivate
{
	constexpr float ListHeight = 340.f;
	constexpr float LineHeight = 24.f;
	const FMargin LinePadding(8.f, 0.f);
}

void SPrismNamePicker::Construct(const FArguments& InArgs, const FPrismTokenTable& InTable, const UPrismTheme& InTheme)
{
	using namespace PrismNamePickerPrivate;
	Table = &InTable;
	Theme = &InTheme;
	Tokens = InArgs._Tokens;
	GetNote = InArgs._GetNote;
	OnChosen = InArgs._OnChosen;
	OnCancel = InArgs._OnCancel;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.f)
		[
			SAssignNew(SearchBox, SSearchBox)
			.InitialText(FText::FromString(InArgs._Search))
			.HintText(LOCTEXT("SearchTokens", "Search tokens"))
			.OnTextChanged_Lambda([this](const FText& Text) { Refresh(Text.ToString()); })
			.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type Type)
			{
				if (Type == ETextCommit::OnEnter)
				{
					ChooseCurrent();
				}
			})
			.OnKeyDownHandler(this, &SPrismNamePicker::OnSearchKeyDown)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBox)
			.MaxDesiredHeight(ListHeight)
			[
				SAssignNew(List, SListView<FPrismPickerItemPtr>)
				.ListItemsSource(&Items)
				// Without a selection the engine's rows take no click and do not light up under the mouse.
				.SelectionMode(ESelectionMode::Single)
				.OnIsSelectableOrNavigable_Lambda([](FPrismPickerItemPtr Item) { return Item.IsValid() && !Item->IsHeading(); })
				.OnGenerateRow_Lambda([](FPrismPickerItemPtr Item, const TSharedRef<STableViewBase>& Owner)
				{
					return SNew(STableRow<FPrismPickerItemPtr>, Owner)
						.Style(&PrismEditorStyle::GetPickerRowStyle())
						.ShowSelection(!Item->IsHeading())
						[
							SNew(SBox)
							.HeightOverride(LineHeight)
							.Padding(LinePadding)
							.VAlign(VAlign_Center)
							[
								PrismTokenPicker::MakeLine(*Item)
							]
						];
				})
				.OnMouseButtonClick(this, &SPrismNamePicker::Choose)
			]
		]
	];
	Refresh(InArgs._Search);
}

TSharedRef<SWidget> SPrismNamePicker::GetSearchBox() const
{
	return SearchBox.ToSharedRef();
}

void SPrismNamePicker::Refresh(const FString& Search)
{
	Items.Reset();
	if (const UPrismTheme* Shown = Theme.Get())
	{
		Items = PrismTokenPicker::MakeItems(*Table->Kind, *Shown, Search, Tokens);
	}
	for (const FPrismPickerItemPtr& Item : Items)
	{
		if (!Item->IsHeading() && GetNote.IsBound())
		{
			Item->Note = GetNote.Execute(Item->Token);
		}
	}
	List->RequestListRefresh();
	List->ClearSelection();
	if (!Search.IsEmpty())
	{
		// Enter takes it.
		MoveChoice(1);
	}
}

void SPrismNamePicker::MoveChoice(int32 Direction)
{
	const TArray<FPrismPickerItemPtr> Chosen = List->GetSelectedItems();
	if (const FPrismPickerItemPtr Next = PrismTokenPicker::FindNext(Items, Chosen.IsEmpty() ? nullptr : Chosen[0], Direction))
	{
		List->SetSelection(Next);
		List->RequestScrollIntoView(Next);
	}
}

void SPrismNamePicker::ChooseCurrent()
{
	const TArray<FPrismPickerItemPtr> Chosen = List->GetSelectedItems();
	Choose(Chosen.IsEmpty() ? PrismTokenPicker::FindNext(Items, nullptr, 1) : Chosen[0]);
}

FReply SPrismNamePicker::OnSearchKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Down || Event.GetKey() == EKeys::Up)
	{
		MoveChoice(Event.GetKey() == EKeys::Down ? 1 : -1);
		return FReply::Handled();
	}
	if (Event.GetKey() == EKeys::Escape && OnCancel.IsBound())
	{
		OnCancel.Execute();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SPrismNamePicker::Choose(FPrismPickerItemPtr Item)
{
	if (Item.IsValid() && !Item->IsHeading())
	{
		OnChosen.ExecuteIfBound(Item->Token);
	}
}

#undef LOCTEXT_NAMESPACE
