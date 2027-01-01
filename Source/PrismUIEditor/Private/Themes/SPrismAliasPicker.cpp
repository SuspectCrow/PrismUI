#include "Themes/SPrismAliasPicker.h"

#include "DetailLayoutBuilder.h"
#include "Styling/AppStyle.h"
#include "Themes/PrismThemeTokens.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismAliasPickerPrivate
{
	constexpr float Width = 320.f;
}

void SPrismAliasPicker::Construct(const FArguments& InArgs, const FPrismTokenTable& InTable, const UPrismTheme& InTheme, FName InToken)
{
	using namespace PrismAliasPickerPrivate;
	TArray<FName> Tokens;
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
		[
			SAssignNew(Names, SPrismNamePicker, InTable, InTheme)
			.Tokens(Tokens)
			.OnChosen(InArgs._OnChosen)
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
}

#undef LOCTEXT_NAMESPACE
