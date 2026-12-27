#include "Themes/SPrismTokenEditor.h"

#include "Core/PrismTheme.h"
#include "DetailLayoutBuilder.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Themes/SPrismCreateToken.h"
#include "Themes/SPrismTokenTable.h"
#include "Themes/SPrismTokenValuePane.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismTokenEditorPrivate
{
	constexpr float SideWidth = 170.f;
	constexpr float SearchWidth = 300.f;
	constexpr float MarkSize = 16.f;
	constexpr float Margin = 8.f;

	TSharedRef<SWidget> MakeText(TAttribute<FText> Text, const FSlateColor& Color = FSlateColor::UseForeground())
	{
		return SNew(STextBlock).Text(MoveTemp(Text)).Font(IDetailLayoutBuilder::GetDetailFont()).ColorAndOpacity(Color);
	}

	/** A line of the left side: a name, how many tokens it has, lit while it is the one shown. */
	TSharedRef<SWidget> MakeSideLine(const FText& Name, int32 Count, bool bOn, TFunction<void()> OnClick)
	{
		return SNew(SBorder)
			.BorderImage(bOn ? PrismEditorStyle::GetBrush(PrismEditorStyle::ButtonOn) : FAppStyle::GetNoBrush())
			.Padding(0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(FMargin(8.f, 3.f))
				.OnClicked_Lambda([OnClick = MoveTemp(OnClick)]()
				{
					OnClick();
					return FReply::Handled();
				})
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					[
						MakeText(Name, bOn ? FSlateColor(PrismEditorStyle::ChipText) : FSlateColor::UseForeground())
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						MakeText(FText::AsNumber(Count), FSlateColor::UseSubduedForeground())
					]
				]
			];
	}

	TSharedRef<SWidget> MakeSideTitle(const FText& Title)
	{
		return SNew(SBox)
			.Padding(FMargin(8.f, 8.f, 8.f, 4.f))
			[
				SNew(STextBlock)
				.Text(Title)
				.Font(IDetailLayoutBuilder::GetDetailFontBold())
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			];
	}
}

void SPrismTokenEditor::Construct(const FArguments&, const TSharedRef<FPrismTokenEditorModel>& InModel)
{
	using namespace PrismTokenEditorPrivate;
	Model = InModel;
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(0.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(Margin)
			[
				MakeTop()
			]
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SBox)
						.WidthOverride(SideWidth)
						.Padding(FMargin(Margin, 0.f, Margin, Margin))
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								SAssignNew(Side, SVerticalBox)
							]
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					[
						SNew(SPrismTokenTable, InModel)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SPrismTokenValuePane, InModel)
					]
				]
				+ SOverlay::Slot()
				.HAlign(HAlign_Left)
				.VAlign(VAlign_Bottom)
				.Padding(FMargin(Margin, 0.f))
				[
					SAssignNew(CreateSlot, SBox)
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(Margin)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ToolTipText(LOCTEXT("CreateTokenTip", "Add a token to a theme"))
					.OnClicked_Lambda([this]()
					{
						OpenCreate();
						return FReply::Handled();
					})
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						.Padding(0.f, 0.f, 6.f, 0.f)
						[
							SNew(SImage).Image(FAppStyle::GetBrush("Icons.PlusCircle")).ColorAndOpacity(PrismEditorStyle::Purple)
						]
						+ SHorizontalBox::Slot()
						.VAlign(VAlign_Center)
						[
							MakeText(LOCTEXT("CreateToken", "Create Token"))
						]
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				.Padding(16.f, 0.f, 0.f, 0.f)
				[
					MakeText(LOCTEXT("Legend", "From Parent: the theme uses its parent's value. Click it to give the theme its own; the arrow beside a value gives it back."), FSlateColor::UseSubduedForeground())
				]
			]
		]
	];
	FillSide();
	InModel->OnRowsChanged.AddSP(this, &SPrismTokenEditor::FillSide);
	InModel->OnColumnsChanged.AddSP(this, &SPrismTokenEditor::FillSide);
}

TSharedRef<SWidget> SPrismTokenEditor::MakeTop()
{
	using namespace PrismTokenEditorPrivate;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(4.f, 0.f, 8.f, 0.f)
		[
			SNew(SImage)
			.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Mark))
			.DesiredSizeOverride(FVector2D(MarkSize))
			.ColorAndOpacity(PrismEditorStyle::Purple)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock).Text(LOCTEXT("Title", "Token Editor")).Font(IDetailLayoutBuilder::GetDetailFontBold())
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, 8.f, 0.f)
		[
			SNew(SBox)
			.WidthOverride(SearchWidth)
			[
				SAssignNew(SearchBox, SSearchBox)
				.HintText(LOCTEXT("SearchTokens", "Search tokens"))
				.OnTextChanged_Lambda([this](const FText& Text) { Model->SetSearch(Text.ToString()); })
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SComboButton)
			.ToolTipText(LOCTEXT("PreviewTip", "The theme the designer shows every Widget Blueprint with while this window is open. Nothing is saved."))
			.OnGetMenuContent(this, &SPrismTokenEditor::MakePreviewMenu)
			.ButtonContent()
			[
				MakeText(TAttribute<FText>::CreateLambda([this]()
				{
					const UPrismTheme* Shown = Model->GetPreview();
					return FText::Format(LOCTEXT("Preview", "Preview: {0}"), Shown ? PrismThemeFamily::GetTitle(*Shown) : LOCTEXT("PreviewOwn", "Each Screen's Own"));
				}))
			]
		];
}

TSharedRef<SWidget> SPrismTokenEditor::MakePreviewMenu()
{
	FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
	const auto Add = [this, &Menu](const FText& Label, const FText& Tooltip, const UPrismTheme* Theme)
	{
		const TWeakObjectPtr<const UPrismTheme> Weak = Theme;
		Menu.AddMenuEntry(Label, Tooltip, FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateLambda([Kept = Model, Weak]() { Kept->SetPreview(Weak.Get()); }),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([Kept = Model, Weak]() { return Kept->GetPreview() == Weak.Get(); })),
			NAME_None, EUserInterfaceActionType::RadioButton);
	};
	Add(LOCTEXT("PreviewOwn", "Each Screen's Own"), LOCTEXT("PreviewOwnTip", "The theme chosen on the designer's toolbar, else the project's default"), nullptr);
	for (const UPrismTheme* Theme : Model->GetColumns())
	{
		Add(PrismThemeFamily::GetTitle(*Theme), FText::FromString(Theme->GetPathName()), Theme);
	}
	return Menu.MakeWidget();
}

void SPrismTokenEditor::OpenCreate()
{
	if (CreateForm.IsValid())
	{
		FSlateApplication::Get().SetKeyboardFocus(CreateForm->GetNameBox());
		return;
	}
	const TArray<UPrismTheme*> Targets = Model->GetEditableColumns();
	// The group that is shown is most likely where it goes.
	const FString& Group = Model->GetGroup();
	const FString Prefix = Group.IsEmpty() || Group.StartsWith(TEXT(".")) ? FString() : Group + TEXT(".");
	SAssignNew(CreateForm, SPrismCreateToken)
		.Table(Model->GetTableIndex())
		.Name(Prefix)
		.Targets(Targets)
		.Target(Model->GetTheme())
		.Themes(Model->GetColumns())
		.OnCreate_Lambda([this](const FPrismNewToken& New)
		{
			CloseCreate();
			// The search would hide the new row.
			SearchBox->SetText(FText::GetEmpty());
			Model->CreateToken(New);
		})
		.OnCancel(this, &SPrismTokenEditor::CloseCreate);
	CreateSlot->SetContent(SNew(SBorder).BorderImage(FAppStyle::GetBrush("Menu.Background")).Padding(0.f)[CreateForm.ToSharedRef()]);
	FSlateApplication::Get().SetKeyboardFocus(CreateForm->GetNameBox());
}

void SPrismTokenEditor::CloseCreate()
{
	CreateSlot->SetContent(SNullWidget::NullWidget);
	CreateForm.Reset();
}

void SPrismTokenEditor::FillSide()
{
	using namespace PrismTokenEditorPrivate;
	Side->ClearChildren();
	Side->AddSlot().AutoHeight()[MakeSideTitle(LOCTEXT("Kinds", "KIND"))];
	const TArray<FPrismTokenTable>& Tables = PrismThemeTokens::GetTables();
	for (int32 Index = 0; Index < Tables.Num(); ++Index)
	{
		Side->AddSlot().AutoHeight()
		[
			MakeSideLine(Tables[Index].Title, Model->CountTokens(Index), Index == Model->GetTableIndex(), [Kept = Model, Index]() { Kept->SetTable(Index); })
		];
	}
	const TArray<FPrismTokenEditorModel::FGroupCount>& Groups = Model->GetGroups();
	if (Groups.Num() < 2)
	{
		return;
	}
	Side->AddSlot().AutoHeight()[MakeSideTitle(LOCTEXT("Groups", "GROUP"))];
	for (const FPrismTokenEditorModel::FGroupCount& Group : Groups)
	{
		Side->AddSlot().AutoHeight()
		[
			MakeSideLine(FPrismTokenEditorModel::GetGroupTitle(Group.Name), Group.Count, Group.Name == Model->GetGroup(), [Kept = Model, Name = Group.Name]() { Kept->SetGroup(Name); })
		];
	}
}

#undef LOCTEXT_NAMESPACE
