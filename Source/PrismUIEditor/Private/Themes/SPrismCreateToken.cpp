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
#include "Themes/PrismTokenSuggestions.h"
#include "Themes/SPrismAliasPicker.h"
#include "Themes/SPrismNamePicker.h"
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
	constexpr float SuggestionsWidth = 460.f;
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
	bFixedTable = InArgs._bFixedTable;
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
	if (!bFixedTable)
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
	Add(LOCTEXT("NameRow", "Name"), MakeNameRow());
	Add(LOCTEXT("AliasRow", "Follows"), SAssignNew(AliasButton, SComboButton)
		.ToolTipText(LOCTEXT("FollowsTip", "The token the alias takes its value from"))
		.OnGetMenuContent_Lambda([this]() -> TSharedRef<SWidget>
		{
			const UPrismTheme* Theme = Target.Get();
			if (!Theme)
			{
				return SNullWidget::NullWidget;
			}
			return SNew(SPrismAliasPicker, PrismThemeTokens::GetTables()[Table], *Theme, GetToken())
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
			.Text_Lambda([this]()
			{
				const FText Problem = GetProblem();
				return Problem.IsEmpty() ? GetNote() : Problem;
			})
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.AutoWrapText(true)
			.ColorAndOpacity_Lambda([this]() { return GetProblem().IsEmpty() ? FSlateColor::UseSubduedForeground() : FSlateColor(PrismEditorStyle::AmberText); })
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

TSharedRef<SWidget> SPrismCreateToken::MakeNameRow()
{
	SAssignNew(NameBox, SEditableTextBox)
		.Text(FText::FromString(Name))
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.HintText(LOCTEXT("NameHint", "Primary.Hover"))
		.ToolTipText(LOCTEXT("NameTip", "The part before the first dot is the group it is listed in"))
		.OnTextChanged_Lambda([this](const FText& Text)
		{
			Name = Text.ToString();
			FillAsset();
		})
		.OnTextCommitted_Lambda([this](const FText&, ETextCommit::Type Type)
		{
			if (Type == ETextCommit::OnEnter)
			{
				Create();
			}
		})
		.OnKeyDownHandler_Lambda([this](const FGeometry&, const FKeyEvent& Event)
		{
			return bFixedTable || Event.GetKey() != EKeys::Down ? FReply::Unhandled() : OpenSuggestions(Name.TrimStartAndEnd());
		});
	if (bFixedTable)
	{
		return NameBox.ToSharedRef();
	}
	SAssignNew(SuggestionButton, SComboButton)
		.ToolTipText(LOCTEXT("SuggestionsTip", "The names other themes and Prism's widgets know, which Add To has no value of its own for. The Down key in the name opens the list with what is typed."))
		.OnGetMenuContent(this, &SPrismCreateToken::MakeSuggestions)
		.OnMenuOpenChanged_Lambda([this](bool bOpen)
		{
			if (!bOpen)
			{
				SuggestionSearch.Reset();
			}
		});
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			NameBox.ToSharedRef()
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(PrismCreateTokenPrivate::RowGap, 0.f, 0.f, 0.f)
		[
			SuggestionButton.ToSharedRef()
		];
}

FReply SPrismCreateToken::OpenSuggestions(const FString& Search)
{
	SuggestionSearch = Search;
	SuggestionButton->SetIsOpen(true);
	// The button gives its menu the focus only when it is clicked.
	const TSharedPtr<SWidget> Focused = SuggestionSearchBox.Pin();
	return Focused.IsValid() ? FReply::Handled().SetUserFocus(Focused.ToSharedRef(), EFocusCause::SetDirectly) : FReply::Handled();
}

TSharedRef<SWidget> SPrismCreateToken::MakeSuggestions()
{
	const UPrismTheme* Theme = Target.Get();
	if (!Theme)
	{
		return SNullWidget::NullWidget;
	}
	const auto Close = [this]()
	{
		SuggestionButton->SetIsOpen(false);
		FSlateApplication::Get().SetKeyboardFocus(NameBox);
	};
	const TSharedRef<SPrismNamePicker> Names = SNew(SPrismNamePicker, PrismThemeTokens::GetTables()[Table], *Theme)
		.Tokens(GetSuggestions())
		.Search(SuggestionSearch)
		.GetNote_Lambda([this](FName Token)
		{
			const UPrismTheme* Now = Target.Get();
			return Now ? PrismTokenSuggestions::GetStatus(PrismThemeTokens::GetTables()[Table], *Now, Token) : FText::GetEmpty();
		})
		.OnChosen_Lambda([this, Close](FName Chosen)
		{
			SetName(Chosen.ToString());
			Close();
		})
		.OnCancel_Lambda(Close);
	SuggestionSearchBox = Names->GetSearchBox();
	SuggestionButton->SetMenuContentWidgetToFocus(SuggestionSearchBox);
	return SNew(SBox).WidthOverride(PrismCreateTokenPrivate::SuggestionsWidth)[Names];
}

TArray<FName> SPrismCreateToken::GetSuggestions() const
{
	const UPrismTheme* Theme = Target.Get();
	if (bFixedTable || !Theme)
	{
		return {};
	}
	TArray<const UPrismTheme*> Others;
	for (const TWeakObjectPtr<UPrismTheme>& Other : Themes)
	{
		if (Other.IsValid())
		{
			Others.Add(Other.Get());
		}
	}
	return PrismTokenSuggestions::GetNames(PrismThemeTokens::GetTables()[Table], *Theme, Others);
}

FName SPrismCreateToken::GetToken() const
{
	return FName(*Name.TrimStartAndEnd());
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
	FillAsset();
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

void SPrismCreateToken::SetTarget(UPrismTheme* InTarget)
{
	Target = InTarget;
}

void SPrismCreateToken::FillAsset()
{
	const FPrismTokenTable& Kind = PrismThemeTokens::GetTables()[Table];
	const UClass* Wanted = bFixedTable ? Kind.AssetClass : PrismTokenSuggestions::GetAssetClass(Kind, GetToken());
	if (Wanted == AssetClass)
	{
		return;
	}
	AssetClass = Wanted;
	const UObject* Picked = Asset.IsSet() ? Asset->TryLoad() : nullptr;
	if (Picked && Wanted && !Picked->IsA(Wanted))
	{
		// The widgets of the new name could not use it.
		Asset.Reset();
	}
	AssetSlot->SetContent(!Wanted ? SNullWidget::NullWidget : PrismTokenAssetBox::Make(Kind,
		TAttribute<FString>::CreateLambda([this]() { return GetAsset().ToString(); }), [this](const FSoftObjectPath& Path) { Asset = Path; }, Wanted));
}

FSoftObjectPath SPrismCreateToken::GetAsset() const
{
	const FPrismTokenTable& Kind = PrismThemeTokens::GetTables()[Table];
	const UPrismTheme* Theme = Target.Get();
	if (Asset.IsSet() || bFixedTable || !Theme || !Kind.AssetClass)
	{
		return Asset.Get(FSoftObjectPath());
	}
	const void* Inherited = PrismThemeTokens::FindValue(Kind, *Theme, GetToken());
	return Inherited ? static_cast<const FSoftObjectPtr*>(Inherited)->ToSoftObjectPath() : FSoftObjectPath();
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
				FUIAction(FExecuteAction::CreateSPLambda(this, [this, Theme]() { SetTarget(Theme.Get()); })));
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
	if (!bFixedTable)
	{
		const FPrismTokenTable& Kind = PrismThemeTokens::GetTables()[Table];
		const FText Problem = PrismThemeTokens::FindOwnNameProblem(Kind, *Target, Name);
		if (!Problem.IsEmpty() || !bAlias)
		{
			return Problem;
		}
		return AliasOf.IsNone() ? LOCTEXT("NoAlias", "Pick the token it follows.")
			: PrismThemeTokens::LeadsTo(Kind, *Target, AliasOf, GetToken()) ? FText::Format(LOCTEXT("AliasLoop", "{0} takes its value from this name. Pick another token."), FText::FromName(AliasOf))
			: FText::GetEmpty();
	}
	TArray<const UPrismTheme*> Taken;
	for (const TWeakObjectPtr<UPrismTheme>& Theme : Themes)
	{
		if (Theme.IsValid())
		{
			Taken.Add(Theme.Get());
		}
	}
	return PrismThemeTokens::FindNameProblem(PrismThemeTokens::GetTables()[Table], Taken, Name);
}

FText SPrismCreateToken::GetNote() const
{
	const UPrismTheme* Theme = Target.Get();
	const UPrismTheme* Parent = Theme && !bFixedTable ? PrismThemeTokens::FindParentWith(PrismThemeTokens::GetTables()[Table], *Theme, GetToken()) : nullptr;
	if (!Parent)
	{
		return FText::GetEmpty();
	}
	return FText::Format(bAlias ? LOCTEXT("OverrideAlias", "{0} has it from {1}. Create gives {0} an alias of its own.")
		: LOCTEXT("OverrideValue", "{0} has it from {1}. Create gives {0} its own value, which starts as the same."), PrismThemeFamily::GetTitle(*Theme), PrismThemeFamily::GetTitle(*Parent));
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
		New.Name = GetToken();
		New.AliasOf = bAlias ? AliasOf : NAME_None;
		New.Asset = GetAsset();
		OnCreate.ExecuteIfBound(New);
	}
}

#undef LOCTEXT_NAMESPACE
