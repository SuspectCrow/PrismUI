#include "Themes/SPrismTokenTable.h"

#include "ContentBrowserModule.h"
#include "Core/PrismTheme.h"
#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "IContentBrowserSingleton.h"
#include "Layout/PrismRowParts.h"
#include "Modules/ModuleManager.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/SPrismTokenCell.h"
#include "UObject/Package.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBar.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

const FName SPrismTokenTable::NameColumn(TEXT("Name"));

namespace PrismTokenTablePrivate
{
	const FName AddColumn(TEXT("Add"));
	constexpr float NameWidth = 230.f;
	constexpr float ThemeWidth = 190.f;
	/** With the buttons that lead to the asset. */
	constexpr float AssetThemeWidth = 240.f;
	constexpr float AddWidth = 34.f;
	constexpr float RowHeight = 28.f;
	constexpr float HeadingHeight = 26.f;
	constexpr float HeaderHeight = 38.f;
	constexpr float NameIndent = 24.f;
	constexpr int32 SmallFontSize = 8;
	constexpr float LockSize = 10.f;

	FName GetColumnId(const UPrismTheme& Theme)
	{
		return FName(*Theme.GetPathName());
	}

	/** Above a theme's name: what it is to the theme the window is for. */
	FText GetRoleTitle(EPrismColumnRole Role)
	{
		switch (Role)
		{
		case EPrismColumnRole::Current:
			return LOCTEXT("RoleCurrent", "Current Theme");
		case EPrismColumnRole::Parent:
			return LOCTEXT("RoleParent", "Parent Theme");
		case EPrismColumnRole::Child:
			return LOCTEXT("RoleChild", "Child Theme");
		default:
			return LOCTEXT("RoleOther", "Other Theme");
		}
	}

	/** For a menu, where no heading tells a parent from the others. */
	FText GetMenuTitle(const FPrismTokenEditorModel& Model, const UPrismTheme& Theme)
	{
		const FText Title = PrismThemeFamily::GetTitle(Theme);
		return Model.GetRole(Theme) == EPrismColumnRole::Parent ? FText::Format(LOCTEXT("ParentInMenu", "{0} (Parent)"), Title) : Title;
	}

	FText GetRoleTooltip(EPrismColumnRole Role, const UPrismTheme& Theme)
	{
		const FText Path = FText::FromString(Theme.GetPathName());
		switch (Role)
		{
		case EPrismColumnRole::Current:
			return FText::Format(LOCTEXT("RoleCurrentTip", "The theme you opened. What you write here changes this theme only; what it does not have comes from its parent.\n{0}"), Path);
		case EPrismColumnRole::Parent:
			return FText::Format(LOCTEXT("RoleParentTip", "The current theme takes what it does not have from this one. Only to read here: open it in its own window to change it.\n{0}"), Path);
		case EPrismColumnRole::Child:
			return FText::Format(LOCTEXT("RoleChildTip", "This theme takes what it does not have from the current one.\n{0}"), Path);
		default:
			return FText::Format(LOCTEXT("RoleOtherTip", "Neither gives values to the current theme nor takes any.\n{0}"), Path);
		}
	}

	class SRow : public SMultiColumnTableRow<FPrismTokenRowPtr>
	{
	public:
		SLATE_BEGIN_ARGS(SRow) {}
		SLATE_END_ARGS()

		void Construct(const FArguments&, const TSharedRef<STableViewBase>& Owner, const TSharedRef<FPrismTokenEditorModel>& InModel, const FPrismTokenRowPtr& InItem)
		{
			Model = InModel;
			Item = InItem;
			FSuperRowType::Construct(FTableRowArgs()
				.Style(&PrismEditorStyle::GetPickerRowStyle())
				.ShowSelection(!Item->IsHeading()), Owner);
		}

		virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			if (Item->IsHeading() && Event.GetEffectingButton() == EKeys::LeftMouseButton)
			{
				// The row goes with the list it is in.
				const TSharedPtr<FPrismTokenEditorModel> Kept = Model;
				Kept->ToggleGroup(Item->Group);
				return FReply::Handled();
			}
			return FSuperRowType::OnMouseButtonDown(Geometry, Event);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& Column) override
		{
			if (Item->IsHeading())
			{
				return Column == SPrismTokenTable::NameColumn ? MakeHeading() : SNullWidget::NullWidget;
			}
			if (Column == SPrismTokenTable::NameColumn)
			{
				return MakeName();
			}
			UPrismTheme* Theme = SPrismTokenTable::FindColumnTheme(*Model, Column);
			return Theme ? SNew(SPrismTokenCell, Model.ToSharedRef(), *Theme, Item->Token) : SNullWidget::NullWidget;
		}

	private:
		TSharedRef<SWidget> MakeHeading() const
		{
			return SNew(SBox)
				.HeightOverride(HeadingHeight)
				.Padding(FMargin(6.f, 0.f))
				.VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(SImage)
						.Image(FAppStyle::GetBrush(Model->IsClosed(Item->Group) ? "Icons.ChevronRight" : "Icons.ChevronDown"))
						.DesiredSizeOverride(FVector2D(12.0))
						.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(6.f, 0.f)
					[
						SNew(STextBlock)
						.Text(FPrismTokenEditorModel::GetGroupTitle(Item->Group))
						.Font(IDetailLayoutBuilder::GetDetailFontBold())
					]
					+ SHorizontalBox::Slot()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::AsNumber(Item->Count))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					]
				];
		}

		TSharedRef<SWidget> MakeName()
		{
			return SNew(SBox)
				.HeightOverride(RowHeight)
				.Padding(FMargin(NameIndent, 0.f, 4.f, 0.f))
				.VAlign(VAlign_Center)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromName(Item->Token))
						.ToolTipText(FText::FromName(Item->Token))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(SBox)
						.Visibility_Lambda([this]() { return IsHovered() && Model->CanDelete(Item->Token) ? EVisibility::Visible : EVisibility::Hidden; })
						[
							PrismRowParts::MakeDeleteButton(
								FText::Format(LOCTEXT("DeleteTip", "Delete {0} from the current theme and from the others shown here, but not from a parent. Undo brings it back."), FText::FromName(Item->Token)),
								[Kept = Model, Token = Item->Token]() { Kept->DeleteToken(Token); })
						]
					]
				];
		}

		TSharedPtr<FPrismTokenEditorModel> Model;
		FPrismTokenRowPtr Item;
	};
}

UPrismTheme* SPrismTokenTable::FindColumnTheme(const FPrismTokenEditorModel& Model, FName ColumnId)
{
	for (UPrismTheme* Theme : Model.GetColumns())
	{
		if (PrismTokenTablePrivate::GetColumnId(*Theme) == ColumnId)
		{
			return Theme;
		}
	}
	return nullptr;
}

void SPrismTokenTable::Construct(const FArguments&, const TSharedRef<FPrismTokenEditorModel>& InModel)
{
	using namespace PrismTokenTablePrivate;
	Model = InModel;
	const TSharedRef<SScrollBar> ScrollBar = SNew(SScrollBar);
	SAssignNew(Header, SHeaderRow);
	MakeColumns();
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SNew(SScrollBox)
			.Orientation(Orient_Horizontal)
			.ConsumeMouseWheel(EConsumeMouseWheel::Never)
			+ SScrollBox::Slot()
			.FillContentSize(1.f)
			[
				SNew(SBox)
				.MinDesiredWidth_Lambda([this]() { return NameWidth + AddWidth + (Model->GetTable().AssetClass ? AssetThemeWidth : ThemeWidth) * Model->GetColumns().Num(); })
				[
					SAssignNew(List, SListView<FPrismTokenRowPtr>)
					.ListItemsSource(&Model->GetRows())
					.SelectionMode(ESelectionMode::None)
					.HeaderRow(Header)
					.ExternalScrollbar(ScrollBar)
					.OnGenerateRow_Lambda([this](FPrismTokenRowPtr Item, const TSharedRef<STableViewBase>& Owner)
					{
						return SNew(SRow, Owner, Model.ToSharedRef(), Item);
					})
				]
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			ScrollBar
		]
	];
	InModel->OnRowsChanged.AddSP(this, &SPrismTokenTable::OnRowsChanged);
	InModel->OnColumnsChanged.AddSP(this, &SPrismTokenTable::MakeColumns);
}

void SPrismTokenTable::OnRowsChanged()
{
	List->RequestListRefresh();
	const FName New = Model->TakeNewToken();
	if (!New.IsNone())
	{
		if (const FPrismTokenRowPtr* Row = Model->GetRows().FindByPredicate([New](const FPrismTokenRowPtr& Item) { return Item->Token == New; }))
		{
			List->RequestScrollIntoView(*Row);
		}
	}
}

void SPrismTokenTable::MakeColumns()
{
	using namespace PrismTokenTablePrivate;
	Header->ClearColumns();
	Header->AddColumn(SHeaderRow::Column(NameColumn).DefaultLabel(LOCTEXT("NameColumn", "Name")).ManualWidth(NameWidth).VAlignHeader(VAlign_Center));
	for (UPrismTheme* Theme : Model->GetColumns())
	{
		Header->AddColumn(MakeThemeColumn(*Theme));
	}
	Header->AddColumn(SHeaderRow::Column(AddColumn).FixedWidth(AddWidth)
		.VAlignHeader(VAlign_Center)
		.HAlignHeader(HAlign_Center)
		[
			SNew(SComboButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.HasDownArrow(false)
			.ToolTipText(LOCTEXT("AddColumnTip", "Show other themes beside these, or make a new one"))
			.OnGetMenuContent(this, &SPrismTokenTable::MakeAddMenu)
			.ButtonContent()
			[
				SNew(SImage).Image(FAppStyle::GetBrush("Icons.PlusCircle")).ColorAndOpacity(PrismEditorStyle::Purple)
			]
		]);
}

SHeaderRow::FColumn::FArguments SPrismTokenTable::MakeThemeColumn(UPrismTheme& InTheme) const
{
	using namespace PrismTokenTablePrivate;
	const TWeakObjectPtr<UPrismTheme> Theme = &InTheme;
	const EPrismColumnRole Role = Model->GetRole(InTheme);
	SHeaderRow::FColumn::FArguments Column = SHeaderRow::Column(GetColumnId(InTheme));
	Column.FillWidth(1.f)
		.VAlignHeader(VAlign_Center)
		.DefaultTooltip(GetRoleTooltip(Role, InTheme))
		.OnGetMenuContent(FOnGetContent::CreateSP(this, &SPrismTokenTable::MakeColumnMenu, Theme))
		.HeaderContent()
		[
			SNew(SBox)
			.HeightOverride(HeaderHeight)
			.VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(IDetailLayoutBuilder::GetDetailFontBold())
						.Text(GetRoleTitle(Role))
						.ColorAndOpacity(Role == EPrismColumnRole::Parent ? FSlateColor::UseSubduedForeground() : FSlateColor::UseForeground())
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(4.f, 0.f, 0.f, 0.f)
					[
						SNew(SImage)
						.Image(FAppStyle::GetBrush("Icons.Lock"))
						.DesiredSizeOverride(FVector2D(LockSize))
						.ColorAndOpacity(FSlateColor::UseSubduedForeground())
						.Visibility(Role == EPrismColumnRole::Parent ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", SmallFontSize))
					.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					.Text_Lambda([Theme]()
					{
						const UPrismTheme* Shown = Theme.Get();
						if (!Shown)
						{
							return FText::GetEmpty();
						}
						const FText Title = PrismThemeFamily::GetTitle(*Shown);
						return Shown->GetPackage()->IsDirty() ? FText::Format(LOCTEXT("Unsaved", "{0} *"), Title) : Title;
					})
				]
			]
		];
	return Column;
}

TSharedRef<SWidget> SPrismTokenTable::MakeColumnMenu(TWeakObjectPtr<UPrismTheme> Theme) const
{
	FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
	const auto Add = [&Menu, Theme](const FText& Label, const FText& Tooltip, TFunction<void(UPrismTheme&)> Do, bool bEnabled = true)
	{
		Menu.AddMenuEntry(Label, Tooltip, FSlateIcon(), FUIAction(
			FExecuteAction::CreateLambda([Theme, Do = MoveTemp(Do)]()
			{
				if (UPrismTheme* Chosen = Theme.Get())
				{
					Do(*Chosen);
				}
			}),
			FCanExecuteAction::CreateLambda([bEnabled]() { return bEnabled; })));
	};
	const bool bOwn = Theme.Get() == Model->GetTheme();
	Add(LOCTEXT("HideColumn", "Hide Column"), bOwn ? LOCTEXT("HideOwnTip", "This window belongs to this theme, so its column stays")
		: LOCTEXT("HideColumnTip", "The theme stays as it is; the + at the right shows it again"),
		[Kept = Model](UPrismTheme& Chosen) { Kept->ShowColumn(Chosen, false); }, !bOwn);
	Add(LOCTEXT("NewOnTop", "New Theme on Top of It..."), LOCTEXT("NewOnTopTip", "Makes a theme asset with this one as its parent and shows it here"),
		[Kept = Model](UPrismTheme& Chosen)
		{
			if (UPrismTheme* Child = PrismThemeFamily::CreateChild(Chosen))
			{
				Kept->ShowColumn(*Child, true);
			}
		});
	Add(LOCTEXT("OpenTheme", "Open in Its Own Window"), LOCTEXT("OpenThemeTip", "Its name, parent and key glyphs are in the Details there"),
		[](UPrismTheme& Chosen) { GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(&Chosen); }, !bOwn);
	Add(LOCTEXT("Browse", "Show in Content Browser"), FText::GetEmpty(), [](UPrismTheme& Chosen)
	{
		const TArray<UObject*> Assets = { &Chosen };
		FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser")).Get().SyncBrowserToAssets(Assets);
	});
	return Menu.MakeWidget();
}

TSharedRef<SWidget> SPrismTokenTable::MakeAddMenu() const
{
	FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
	Menu.BeginSection(NAME_None, LOCTEXT("NewTheme", "New Theme"));
	for (UPrismTheme* Theme : Model->GetColumns())
	{
		Menu.AddMenuEntry(FText::Format(LOCTEXT("NewOnTopOf", "On Top of {0}..."), PrismTokenTablePrivate::GetMenuTitle(*Model, *Theme)),
			LOCTEXT("NewOnTopTip", "Makes a theme asset with this one as its parent and shows it here"), FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([Kept = Model, Parent = TWeakObjectPtr<UPrismTheme>(Theme)]()
			{
				UPrismTheme* Child = Parent.IsValid() ? PrismThemeFamily::CreateChild(*Parent) : nullptr;
				if (Child)
				{
					Kept->ShowColumn(*Child, true);
				}
			})));
	}
	Menu.EndSection();
	Menu.BeginSection(NAME_None, LOCTEXT("ShownThemes", "Shown Themes"));
	for (UPrismTheme* Theme : PrismThemeFamily::GetAll())
	{
		const TWeakObjectPtr<UPrismTheme> Weak = Theme;
		Menu.AddMenuEntry(PrismTokenTablePrivate::GetMenuTitle(*Model, *Theme), FText::FromString(Theme->GetPathName()), FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateLambda([Kept = Model, Weak]()
				{
					if (UPrismTheme* Chosen = Weak.Get())
					{
						Kept->ShowColumn(*Chosen, !Kept->HasColumn(*Chosen));
					}
				}),
				FCanExecuteAction::CreateLambda([Kept = Model, Weak]() { return Weak.Get() != Kept->GetTheme(); }),
				FIsActionChecked::CreateLambda([Kept = Model, Weak]() { return Weak.IsValid() && Kept->HasColumn(*Weak); })),
			NAME_None, EUserInterfaceActionType::ToggleButton);
	}
	Menu.EndSection();
	return Menu.MakeWidget();
}

#undef LOCTEXT_NAMESPACE
