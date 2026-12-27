#include "Themes/SPrismAliasPicker.h"

#include "Core/PrismTheme.h"
#include "DetailLayoutBuilder.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Themes/PrismThemeTokens.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismAliasPickerPrivate
{
	constexpr float Width = 320.f;
	constexpr float ListHeight = 340.f;
	constexpr float LineHeight = 24.f;
	const FMargin LinePadding(8.f, 0.f);
}

void SPrismAliasPicker::Construct(const FArguments& InArgs, const FPrismTokenTable& InTable, const UPrismTheme& InTheme, FName InToken)
{
	using namespace PrismAliasPickerPrivate;
	Table = &InTable;
	Theme = &InTheme;
	OnChosen = InArgs._OnChosen;
	for (const FName Token : PrismThemeTokens::GetTokens(InTable, { &InTheme }))
	{
		if (InToken.IsNone() || !PrismThemeTokens::LeadsTo(InTable, InTheme, Token, InToken))
		{
			Tokens.Add(Token);
		}
	}

	const TSharedRef<SVerticalBox> Box = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.f)
		[
			SAssignNew(SearchBox, SSearchBox)
			.HintText(LOCTEXT("SearchTokens", "Search tokens"))
			.OnTextChanged_Lambda([this](const FText& Text) { Refresh(Text.ToString()); })
			.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type Type)
			{
				const FPrismPickerItemPtr* First = Items.FindByPredicate([](const FPrismPickerItemPtr& Item) { return !Item->IsHeading(); });
				if (Type == ETextCommit::OnEnter && First)
				{
					Choose(*First);
				}
			})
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
				.OnMouseButtonClick(this, &SPrismAliasPicker::Choose)
			]
		];
	if (InArgs._OnDetach.IsBound())
	{
		Box->AddSlot().AutoHeight()[SNew(SSeparator).Thickness(1.f)];
		Box->AddSlot().AutoHeight()
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ContentPadding(FMargin(8.f, 6.f))
			.ToolTipText(LOCTEXT("OwnValueTip", "Writes the value the alias gives now into this theme: the other token no longer changes it."))
			.OnClicked_Lambda([OnDetach = InArgs._OnDetach]()
			{
				OnDetach.Execute();
				return FReply::Handled();
			})
			[
				SNew(STextBlock)
				.Text(LOCTEXT("OwnValue", "No alias, keep the value"))
				.Font(IDetailLayoutBuilder::GetDetailFont())
			]
		];
	}
	ChildSlot[SNew(SBox).WidthOverride(Width)[Box]];
	Refresh(FString());
}

TSharedRef<SWidget> SPrismAliasPicker::GetSearchBox() const
{
	return SearchBox.ToSharedRef();
}

void SPrismAliasPicker::Refresh(const FString& Search)
{
	Items.Reset();
	if (const UPrismTheme* Shown = Theme.Get())
	{
		Items = PrismTokenPicker::MakeItems(*Table->Kind, *Shown, Search, Tokens);
	}
	List->RequestListRefresh();
}

void SPrismAliasPicker::Choose(FPrismPickerItemPtr Item)
{
	if (Item.IsValid() && !Item->IsHeading())
	{
		OnChosen.ExecuteIfBound(Item->Token);
	}
}

#undef LOCTEXT_NAMESPACE
