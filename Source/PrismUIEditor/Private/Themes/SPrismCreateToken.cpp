#include "Themes/SPrismCreateToken.h"

#include "Core/PrismTheme.h"
#include "DetailLayoutBuilder.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "InputCoreTypes.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismThemeTokens.h"
#include "Themes/PrismTokenAssetBox.h"
#include "Themes/SPrismAliasPicker.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismCreateTokenPrivate
{
	constexpr float Width = 320.f;
	constexpr float LabelWidth = 70.f;
	constexpr float Margin = 10.f;
	constexpr float RowGap = 4.f;
	/** A menu of the form closes alone: the form can be in a menu itself, the token picker's. */
	constexpr bool bCloseSelfOnly = true;

	TSharedRef<SWidget> MakeText(TAttribute<FText> Text)
	{
		return SNew(STextBlock).Text(MoveTemp(Text)).Font(IDetailLayoutBuilder::GetDetailFont());
	}

	TSharedRef<SWidget> MakeRow(const FText& Label, const TSharedRef<SWidget>& Value)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(LabelWidth)[MakeText(Label)]
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				Value
			];
	}
}

void SPrismCreateToken::Construct(const FArguments& InArgs)
{
	using namespace PrismCreateTokenPrivate;
	Table = InArgs._Table;
	Name = InArgs._Name;
	OnCreate = InArgs._OnCreate;
	OnCancel = InArgs._OnCancel;
	Target = InArgs._Target;
	for (UPrismTheme* Theme : InArgs._Targets)
	{
		Targets.Add(Theme);
	}
	Themes = Targets;
	for (UPrismTheme* Theme : InArgs._Themes)
	{
		Themes.AddUnique(Theme);
	}

	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	const auto Add = [&Rows](const FText& Label, const TSharedRef<SWidget>& Value, TAttribute<EVisibility> Visibility = EVisibility::Visible)
	{
		Rows->AddSlot().AutoHeight().Padding(0.f, RowGap)[SNew(SBox).Visibility(MoveTemp(Visibility))[MakeRow(Label, Value)]];
	};
	if (!InArgs._bFixedTable)
	{
		Add(LOCTEXT("KindRow", "Kind"), SNew(SComboButton)
			.ToolTipText(LOCTEXT("KindTip", "What the token holds. An alias takes its value from another token."))
			.OnGetMenuContent(this, &SPrismCreateToken::MakeKindMenu)
			.ButtonContent()
			[
				MakeText(TAttribute<FText>::CreateLambda([this]()
				{
					const FText Single = PrismThemeTokens::GetTables()[Table].Single;
					return bAlias ? FText::Format(LOCTEXT("AliasOfKind", "{0} Alias"), Single) : Single;
				}))
			]);
	}
	Add(LOCTEXT("NameRow", "Name"), SAssignNew(NameBox, SEditableTextBox)
		.Text(FText::FromString(Name))
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.HintText(LOCTEXT("NameHint", "Primary.Hover"))
		.ToolTipText(LOCTEXT("NameTip", "The part before the first dot is the group it is listed in"))
		.OnTextChanged_Lambda([this](const FText& Text) { Name = Text.ToString(); })
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type Type)
		{
			if (Type == ETextCommit::OnEnter)
			{
				Create();
			}
		}));
	Add(LOCTEXT("AliasRow", "Follows"), SAssignNew(AliasButton, SComboButton)
		.ToolTipText(LOCTEXT("FollowsTip", "The token the alias takes its value from"))
		.OnGetMenuContent_Lambda([this]() -> TSharedRef<SWidget>
		{
			const UPrismTheme* Theme = Target.Get();
			if (!Theme)
			{
				return SNullWidget::NullWidget;
			}
			return SNew(SPrismAliasPicker, PrismThemeTokens::GetTables()[Table], *Theme, NAME_None)
				.OnChosen_Lambda([this](FName Chosen)
				{
					AliasOf = Chosen;
					AliasButton->SetIsOpen(false);
					FSlateApplication::Get().SetKeyboardFocus(NameBox);
				});
		})
		.ButtonContent()
		[
			MakeText(TAttribute<FText>::CreateLambda([this]() { return AliasOf.IsNone() ? LOCTEXT("PickToken", "Pick a token...") : FText::FromName(AliasOf); }))
		],
		TAttribute<EVisibility>::CreateLambda([this]() { return bAlias ? EVisibility::Visible : EVisibility::Collapsed; }));
	Add(LOCTEXT("AssetRow", "Asset"), SAssignNew(AssetSlot, SBox),
		TAttribute<EVisibility>::CreateLambda([this]() { return PrismThemeTokens::GetTables()[Table].AssetClass ? EVisibility::Visible : EVisibility::Collapsed; }));
	FillAsset();
	Add(LOCTEXT("ThemeRow", "Add to"), SNew(SComboButton)
		.ToolTipText(LOCTEXT("AddToTip", "The theme the token is written to. Themes on top of it know the token too."))
		.OnGetMenuContent(this, &SPrismCreateToken::MakeThemeMenu)
		.ButtonContent()
		[
			MakeText(TAttribute<FText>::CreateLambda([this]() { return Target.IsValid() ? PrismThemeFamily::GetTitle(*Target) : FText::GetEmpty(); }))
		]);
	Rows->AddSlot().AutoHeight().Padding(0.f, RowGap)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, RowGap, 0.f)
		[
			SNew(STextBlock)
			.Text(this, &SPrismCreateToken::GetProblem)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.AutoWrapText(true)
			.ColorAndOpacity(PrismEditorStyle::AmberText)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SButton)
			.Text(LOCTEXT("CreateButton", "Create"))
			.ToolTipText(LOCTEXT("CreateTip", "Adds the token to the theme"))
			.IsEnabled_Lambda([this]() { return GetProblem().IsEmpty(); })
			.OnClicked_Lambda([this]()
			{
				Create();
				return FReply::Handled();
			})
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(RowGap, 0.f, 0.f, 0.f)
		[
			SNew(SButton)
			.Text(LOCTEXT("CancelButton", "Cancel"))
			.ToolTipText(LOCTEXT("CancelTip", "Closes the form without a new token"))
			.OnClicked_Lambda([this]()
			{
				OnCancel.ExecuteIfBound();
				return FReply::Handled();
			})
		]
	];
	ChildSlot[SNew(SBox).MinDesiredWidth(Width).Padding(Margin)[Rows]];
}

FReply SPrismCreateToken::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& KeyEvent)
{
	if (KeyEvent.GetKey() == EKeys::Escape && OnCancel.IsBound())
	{
		OnCancel.Execute();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, KeyEvent);
}

TSharedRef<SWidget> SPrismCreateToken::GetNameBox() const
{
	return NameBox.ToSharedRef();
}

void SPrismCreateToken::SetName(const FString& InName)
{
	Name = InName;
	NameBox->SetText(FText::FromString(InName));
}

void SPrismCreateToken::SetKind(int32 InTable, bool bInAlias)
{
	bAlias = bInAlias;
	if (InTable != Table)
	{
		Table = InTable;
		AliasOf = NAME_None;
		Asset.Reset();
		FillAsset();
	}
}

void SPrismCreateToken::FillAsset()
{
	const FPrismTokenTable& Kind = PrismThemeTokens::GetTables()[Table];
	AssetSlot->SetContent(!Kind.AssetClass ? SNullWidget::NullWidget : PrismTokenAssetBox::Make(Kind,
		TAttribute<FString>::CreateLambda([this]() { return Asset.ToString(); }), [this](const FSoftObjectPath& Path) { Asset = Path; }));
}

TSharedRef<SWidget> SPrismCreateToken::MakeKindMenu()
{
	FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr, nullptr, PrismCreateTokenPrivate::bCloseSelfOnly);
	const TArray<FPrismTokenTable>& Tables = PrismThemeTokens::GetTables();
	for (int32 Index = 0; Index < Tables.Num(); ++Index)
	{
		Menu.AddMenuEntry(Tables[Index].Single, FText::GetEmpty(), FSlateIcon(), FUIAction(FExecuteAction::CreateSP(this, &SPrismCreateToken::SetKind, Index, false)));
		if (Tables[Index].Aliases)
		{
			Menu.AddMenuEntry(FText::Format(LOCTEXT("AliasOfKind", "{0} Alias"), Tables[Index].Single), FText::GetEmpty(), FSlateIcon(),
				FUIAction(FExecuteAction::CreateSP(this, &SPrismCreateToken::SetKind, Index, true)));
		}
	}
	return Menu.MakeWidget();
}

TSharedRef<SWidget> SPrismCreateToken::MakeThemeMenu()
{
	FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr, nullptr, PrismCreateTokenPrivate::bCloseSelfOnly);
	for (const TWeakObjectPtr<UPrismTheme>& Theme : Targets)
	{
		if (Theme.IsValid())
		{
			Menu.AddMenuEntry(PrismThemeFamily::GetTitle(*Theme), FText::FromString(Theme->GetPathName()), FSlateIcon(),
				FUIAction(FExecuteAction::CreateSPLambda(this, [this, Theme]() { Target = Theme; })));
		}
	}
	return Menu.MakeWidget();
}

FText SPrismCreateToken::GetProblem() const
{
	if (!Target.IsValid())
	{
		return LOCTEXT("NoTheme", "There is no theme asset to add it to.");
	}
	TArray<const UPrismTheme*> Taken;
	for (const TWeakObjectPtr<UPrismTheme>& Theme : Themes)
	{
		if (Theme.IsValid())
		{
			Taken.Add(Theme.Get());
		}
	}
	const FText Problem = PrismThemeTokens::FindNameProblem(PrismThemeTokens::GetTables()[Table], Taken, Name);
	return Problem.IsEmpty() && bAlias && AliasOf.IsNone() ? LOCTEXT("NoAlias", "Pick the token it follows.") : Problem;
}

void SPrismCreateToken::Create()
{
	if (GetProblem().IsEmpty())
	{
		// Whoever takes the token closes the form.
		const TSharedRef<SWidget> Kept = AsShared();
		FPrismNewToken New;
		New.Table = Table;
		New.Theme = Target.Get();
		New.Name = FName(*Name.TrimStartAndEnd());
		New.AliasOf = bAlias ? AliasOf : NAME_None;
		New.Asset = Asset;
		OnCreate.ExecuteIfBound(New);
	}
}

#undef LOCTEXT_NAMESPACE
