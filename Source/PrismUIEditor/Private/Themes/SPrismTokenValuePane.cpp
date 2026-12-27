#include "Themes/SPrismTokenValuePane.h"

#include "DetailLayoutBuilder.h"
#include "IDetailsView.h"
#include "Layout/PrismRowParts.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SPrismTokenValuePane)

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismTokenValuePanePrivate
{
	constexpr float Width = 380.f;
}

void UPrismTokenValue::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (OnEdited)
	{
		OnEdited(Event.ChangeType);
	}
}

void SPrismTokenValuePane::Construct(const FArguments&, const TSharedRef<FPrismTokenEditorModel>& InModel)
{
	Model = InModel;
	InModel->OnCellSelected.AddSP(this, &SPrismTokenValuePane::Show);
	InModel->OnValuesChanged.AddSP(this, &SPrismTokenValuePane::Read);

	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	Args.bAllowSearch = false;
	Args.bShowOptions = false;
	View = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(Args);
	View->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateSPLambda(this, [this](const FPropertyAndParent& Row)
	{
		const FProperty* Member = GetMember();
		return &Row.Property == Member || Row.ParentProperties.Contains(Member);
	}));

	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(PrismTokenValuePanePrivate::Width)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(0.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(10.f, 8.f, 4.f, 4.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(IDetailLayoutBuilder::GetDetailFontBold())
						.Text_Lambda([this]()
						{
							const UPrismTheme* Theme = Model->GetCellTheme();
							return Theme ? FText::Format(LOCTEXT("PaneTitle", "{0} in {1}"), FText::FromName(Model->GetCellToken()), PrismThemeFamily::GetTitle(*Theme)) : FText::GetEmpty();
						})
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.X"), LOCTEXT("PaneClose", "Close"), [this]() { Model->SelectCell(nullptr, NAME_None); })
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(10.f, 0.f, 10.f, 6.f)
				[
					SNew(STextBlock)
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					.AutoWrapText(true)
					.Text(LOCTEXT("PaneInherited", "From the parent theme. An edit writes the whole value into this one."))
					.Visibility_Lambda([this]()
					{
						const UPrismTheme* Theme = Model->GetCellTheme();
						return Theme && PrismThemeTokens::GetSource(Model->GetTable(), *Theme, Model->GetCellToken()) == EPrismTokenSource::Parent ? EVisibility::Visible : EVisibility::Collapsed;
					})
				]
				+ SVerticalBox::Slot()
				.FillHeight(1.f)
				[
					View.ToSharedRef()
				]
			]
		]
	];
	Show();
}

SPrismTokenValuePane::~SPrismTokenValuePane()
{
	if (Value.IsValid())
	{
		Value->OnEdited = nullptr;
	}
}

const FProperty* SPrismTokenValuePane::GetMember() const
{
	// Named as the theme's own map of them.
	return UPrismTokenValue::StaticClass()->FindPropertyByName(Model->GetTable().Values->GetFName());
}

void SPrismTokenValuePane::Show()
{
	if (Value.IsValid())
	{
		Value->OnEdited = nullptr;
		Value.Reset();
	}
	UPrismTheme* Theme = Model->GetCellTheme();
	const bool bShown = Theme && Model->GetTable().IsStruct() && GetMember();
	SetVisibility(bShown ? EVisibility::Visible : EVisibility::Collapsed);
	if (!bShown)
	{
		View->SetObject(nullptr);
		return;
	}
	Value.Reset(NewObject<UPrismTokenValue>(Theme, NAME_None, RF_Transient));
	Read();
	Value->OnEdited = [this](EPropertyChangeType::Type Change) { Write(Change); };
	View->SetObject(Value.Get(), /*bForceRefresh*/ true);
}

void SPrismTokenValuePane::Read()
{
	const UPrismTheme* Theme = Model->GetCellTheme();
	if (bWriting || !Value.IsValid() || !Theme || !Model->GetTable().IsStruct())
	{
		return;
	}
	const FProperty* Member = GetMember();
	const void* Now = PrismThemeTokens::FindValue(Model->GetTable(), *Theme, Model->GetCellToken());
	void* Shown = Member->ContainerPtrToValuePtr<void>(Value.Get());
	if (Now && !Member->Identical(Shown, Now))
	{
		Member->CopyCompleteValue(Shown, Now);
	}
}

void SPrismTokenValuePane::Write(EPropertyChangeType::Type Change)
{
	if (UPrismTheme* Theme = Model->GetCellTheme())
	{
		const TGuardValue<bool> Guard(bWriting, true);
		// Inside the undo step of the row that was edited.
		PrismThemeTokens::SetValue(Model->GetTable(), *Theme, Model->GetCellToken(), GetMember()->ContainerPtrToValuePtr<void>(Value.Get()), Change);
	}
}

#undef LOCTEXT_NAMESPACE
