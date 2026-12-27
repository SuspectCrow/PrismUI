#include "Gradient/SPrismGradientLibrary.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "DetailLayoutBuilder.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/SPrismGradientStrip.h"
#include "PrismEditorStyle.h"
#include "Styles/PrismGradientPreset.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientLibraryPrivate
{
	constexpr float Margin = 14.f;
	constexpr float StripWidth = 140.f;
	constexpr float StripHeight = 20.f;
	constexpr float RowHeight = 30.f;
}

void SPrismGradientLibrary::Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientView>& InView)
{
	using namespace PrismGradientLibraryPrivate;
	View = InView;
	bTokens = InArgs._bTokens;
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Margin * 0.5f)
		[
			SNew(SSearchBox)
			.HintText(LOCTEXT("SearchGradients", "Search gradients"))
			.OnTextChanged_Lambda([this](const FText& Text)
			{
				Search = Text.ToString();
				Filter();
			})
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SAssignNew(List, SListView<FChoicePtr>)
				.ListItemsSource(&Shown)
				// Without a selection the engine's rows take no click and do not light up under the mouse.
				.SelectionMode(ESelectionMode::Single)
				.OnGenerateRow(this, &SPrismGradientLibrary::MakeRow)
				.OnMouseButtonClick(this, &SPrismGradientLibrary::Choose)
			]
			+ SOverlay::Slot()
			.VAlign(VAlign_Top)
			.Padding(Margin)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.Visibility_Lambda([this]() { return All.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
				.Text(bTokens ? LOCTEXT("NoTokens", "The theme has no gradients yet. Add one under Gradients in the theme: a name and a Prism Gradient Preset.")
					: LOCTEXT("NoPresets", "The project has no Prism Gradient Preset yet. Save as Preset on the Custom page makes one of this gradient."))
			]
		]
	];
	Refresh();
}

void SPrismGradientLibrary::Refresh()
{
	All.Reset();
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	if (!Session.IsValid())
	{
		return;
	}
	const UPrismTheme* Theme = Session->FindTheme();
	const auto Add = [this, Theme](const UPrismGradientPreset& Preset, const FText& Name, const FText& Tooltip)
	{
		const FChoicePtr Choice = All.Add_GetRef(MakeShared<FPrismGradientChoice>());
		Choice->Name = Name;
		Choice->Tooltip = Tooltip;
		Choice->Model = MakeShared<FPrismGradientModel>();
		Choice->Model->SetGradient(Preset.Stops, Preset.bBlendLikeFigma, Theme);
		return Choice;
	};
	if (bTokens)
	{
		for (const FName Token : UPrismThemeLibrary::GetGradientTokenOptions())
		{
			const TSoftObjectPtr<UPrismGradientPreset>* Entry = Token.IsNone() || !Theme ? nullptr : Theme->FindGradient(Token);
			if (const UPrismGradientPreset* Preset = Entry ? Entry->LoadSynchronous() : nullptr)
			{
				Add(*Preset, FText::FromName(Token), FText::Format(LOCTEXT("TokenChoiceTip", "Draws the theme's {0} ({1}): it changes with the theme."),
					FText::FromName(Token), FText::FromString(Preset->GetName())))->Token = Token;
			}
		}
	}
	else
	{
		TArray<FAssetData> Assets;
		IAssetRegistry::GetChecked().GetAssetsByClass(UPrismGradientPreset::StaticClass()->GetClassPathName(), Assets);
		Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
		for (const FAssetData& Asset : Assets)
		{
			if (const UPrismGradientPreset* Preset = Cast<UPrismGradientPreset>(Asset.GetAsset()))
			{
				Add(*Preset, FText::FromName(Asset.AssetName), FText::Format(LOCTEXT("PresetChoiceTip", "Draws the preset {0}: an edit of the preset changes this gradient too."),
					FText::FromName(Asset.PackageName)))->Preset = Asset.GetSoftObjectPath();
			}
		}
	}
	Filter();
}

void SPrismGradientLibrary::Filter()
{
	Shown = All.FilterByPredicate([this](const FChoicePtr& Choice) { return Search.IsEmpty() || Choice->Name.ToString().Contains(Search); });
	List->RequestListRefresh();
}

bool SPrismGradientLibrary::IsCurrent(const FPrismGradientChoice& Choice) const
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	if (!Session.IsValid())
	{
		return false;
	}
	return bTokens ? Session->GetThemeGradient() == Choice.Token
		: Session->GetThemeGradient().IsNone() && Session->GetPreset() && FSoftObjectPath(Session->GetPreset()) == Choice.Preset;
}

void SPrismGradientLibrary::Choose(FChoicePtr Choice)
{
	const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
	if (!Session.IsValid() || !Choice.IsValid())
	{
		return;
	}
	if (bTokens)
	{
		Session->UseThemeGradient(Choice->Token);
	}
	else if (UPrismGradientPreset* Preset = Cast<UPrismGradientPreset>(Choice->Preset.TryLoad()))
	{
		Session->UsePreset(Preset);
	}
}

TSharedRef<ITableRow> SPrismGradientLibrary::MakeRow(FChoicePtr Choice, const TSharedRef<STableViewBase>& Table)
{
	using namespace PrismGradientLibraryPrivate;
	return SNew(STableRow<FChoicePtr>, Table)
		.Style(&PrismEditorStyle::GetPickerRowStyle())
		// What is drawn now is marked, not what was clicked last: an undo changes it.
		.ShowSelection(false)
		.ToolTipText(Choice->Tooltip)
		[
			SNew(SBorder)
			.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Solid))
			.BorderBackgroundColor_Lambda([this, Choice]() { return IsCurrent(*Choice) ? PrismEditorStyle::SelectedRow : FLinearColor::Transparent; })
			.Padding(FMargin(Margin, 0.f))
			.VAlign(VAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.WidthOverride(StripWidth)
					.HeightOverride(StripHeight)
					.Padding(0.f, 1.f)
					[
						SNew(SPrismGradientStrip, Choice->Model.ToSharedRef())
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				.Padding(Margin * 0.5f, 0.f, 0.f, 0.f)
				[
					SNew(SBox)
					.HeightOverride(RowHeight)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
						.Text(Choice->Name)
					]
				]
			]
		];
}

#undef LOCTEXT_NAMESPACE
