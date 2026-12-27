#include "Gradient/SPrismGradientPanel.h"

#include "DetailLayoutBuilder.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Fill/PrismFillEdit.h"
#include "Fill/PrismFillTabs.h"
#include "Fill/SPrismImagePage.h"
#include "Fill/SPrismMaterialGallery.h"
#include "Fill/SPrismMaterialPage.h"
#include "Fill/SPrismSolidPage.h"
#include "Framework/Commands/GenericCommands.h"
#include "Framework/Commands/UICommandList.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/SPrismGradientLibrary.h"
#include "Gradient/SPrismGradientShapeBar.h"
#include "Gradient/SPrismGradientStopList.h"
#include "Gradient/SPrismGradientStrip.h"
#include "Gradient/SPrismGradientToolbar.h"
#include "Layout/PrismRowParts.h"
#include "Styling/AppStyle.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/SPrismTokenPicker.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientPanelPrivate
{
	/** At both sides of everything, as wide as a row's. */
	constexpr float Margin = 14.f;
	constexpr float Gap = 10.f;
}

void SPrismGradientPanel::Construct(const FArguments&, const TSharedRef<FPrismGradientEditSession>& InSession)
{
	using namespace PrismGradientPanelPrivate;
	View = InSession->GetView();
	StopList = SNew(SPrismGradientStopList, InSession);
	BindCommands();
	Fill = FPrismFillEdit::Make(*InSession);

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
		.Padding(FMargin(0.f, Gap, 0.f, 0.f))
		[
			Fill.IsValid() ? MakeFill(InSession)
				: SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[MakePageTabs(*InSession)]
				+ SVerticalBox::Slot().FillHeight(1.f)[MakeGradient(InSession)]
		]
	];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeGradient(const TSharedRef<FPrismGradientEditSession>& InSession)
{
	return SNew(SWidgetSwitcher)
		.WidgetIndex_Lambda([View = View]() { return View->Page; })
		+ SWidgetSwitcher::Slot()[MakeCustomPage(InSession)]
		+ SWidgetSwitcher::Slot()[MakeLibraryPage(false)]
		+ SWidgetSwitcher::Slot()[MakeLibraryPage(true)];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeFill(const TSharedRef<FPrismGradientEditSession>& InSession)
{
	using namespace PrismGradientPanelPrivate;
	const TSharedRef<FPrismFillEdit> Edit = Fill.ToSharedRef();
	const auto GetTab = [Edit]() { return static_cast<int32>(Edit->GetTab()); };
	// In the order of EPrismFillTab. The pages of a kind that is not looked at are never made.
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SWidgetSwitcher)
			.WidgetIndex_Lambda(GetTab)
			+ SWidgetSwitcher::Slot()[MakeFillPageTabs({ LOCTEXT("CustomPage", "Custom"), LOCTEXT("TokensPage", "Tokens") })]
			+ SWidgetSwitcher::Slot()[MakePageTabs(*InSession)]
			+ SWidgetSwitcher::Slot()[MakeFillPageTabs({ LOCTEXT("CustomPage", "Custom") })]
			+ SWidgetSwitcher::Slot()[MakeFillPageTabs({ LOCTEXT("CustomPage", "Custom"), LOCTEXT("MaterialsPage", "Materials") })]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			PrismFillTabs::Make(Edit)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.f, 0.f, 0.f, Gap)
		[
			SNew(SSeparator).Thickness(1.f)
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SWidgetSwitcher)
			.WidgetIndex_Lambda(GetTab)
			+ SWidgetSwitcher::Slot()[SNew(SPrismLazy, [this]() { return MakeSolid(); })]
			+ SWidgetSwitcher::Slot()[MakeGradient(InSession)]
			+ SWidgetSwitcher::Slot()[SNew(SPrismLazy, [Edit]() -> TSharedRef<SWidget> { return SNew(SPrismImagePage, Edit); })]
			+ SWidgetSwitcher::Slot()[SNew(SPrismLazy, [this]() { return MakeMaterial(); })]
		];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeFillPageTabs(TArray<FText> Names)
{
	using namespace PrismGradientPanelPrivate;
	return SNew(SBox)
		.Padding(Margin, 0.f, Margin, Gap)
		[
			PrismRowParts::MakeSegments(Names, [View = View]() { return TOptional<int32>(View->Page); }, [View = View](int32 Page) { View->Page = Page; })
		];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeSolid()
{
	return SNew(SWidgetSwitcher)
		.WidgetIndex_Lambda([View = View]() { return View->Page; })
		+ SWidgetSwitcher::Slot()[SAssignNew(SolidPage, SPrismSolidPage, Fill.ToSharedRef())]
		+ SWidgetSwitcher::Slot()
		[
			SNew(SPrismLazy, [Fill = Fill]() -> TSharedRef<SWidget> { return SNew(SPrismTokenPicker).Field(Fill->GetColorField()).bInWindow(true); })
		];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeMaterial()
{
	return SNew(SWidgetSwitcher)
		.WidgetIndex_Lambda([View = View]() { return View->Page; })
		+ SWidgetSwitcher::Slot()[SNew(SPrismMaterialPage, Fill.ToSharedRef()).OnPick_Lambda([View = View]() { View->Page = 1; })]
		+ SWidgetSwitcher::Slot()[SNew(SPrismLazy, [View = View, Fill = Fill]() -> TSharedRef<SWidget>
		{
			return SNew(SPrismMaterialGallery, Fill.ToSharedRef()).OnEdit_Lambda([View]() { View->Page = EPage::Custom; });
		})];
}

bool SPrismGradientPanel::ShowsStops() const
{
	return View->Page == EPage::Custom && (!Fill.IsValid() || Fill->GetTab() == EPrismFillTab::Gradient);
}

void SPrismGradientPanel::BindCommands()
{
	Commands = MakeShared<FUICommandList>();
	Commands->MapAction(FGenericCommands::Get().Undo,
		FExecuteAction::CreateLambda([]() { GEditor->UndoTransaction(); }),
		FCanExecuteAction::CreateLambda([]() { return GEditor && GEditor->Trans && GEditor->Trans->CanUndo(); }));
	Commands->MapAction(FGenericCommands::Get().Redo,
		FExecuteAction::CreateLambda([]() { GEditor->RedoTransaction(); }),
		FCanExecuteAction::CreateLambda([]() { return GEditor && GEditor->Trans && GEditor->Trans->CanRedo(); }));
	StopCommands = MakeShared<FUICommandList>();
	StopList->BindCommands(*StopCommands);
}

TSharedRef<SWidget> SPrismGradientPanel::MakePageTabs(const FPrismGradientEditSession& InSession)
{
	using namespace PrismGradientPanelPrivate;
	// A preset asset is itself one: there is nothing to choose from.
	if (!InSession.HasPresetProperty())
	{
		View->Page = EPage::Custom;
		return SNullWidget::NullWidget;
	}
	TArray<FText> Names = { LOCTEXT("CustomPage", "Custom"), LOCTEXT("PresetsPage", "Presets") };
	if (InSession.HasTokenProperty())
	{
		Names.Add(LOCTEXT("TokensPage", "Tokens"));
	}
	return SNew(SBox)
		.Padding(Margin, 0.f, Margin, Gap)
		[
			PrismRowParts::MakeSegments(Names, [View = View]() { return TOptional<int32>(View->Page); }, [View = View](int32 Page) { View->Page = Page; })
		];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeLibraryPage(bool bTokens)
{
	// Made when it is first looked at: it loads every preset.
	return SNew(SPrismLazy, [View = View, bTokens]() -> TSharedRef<SWidget>
	{
		return SNew(SPrismGradientLibrary, View.ToSharedRef()).bTokens(bTokens);
	});
}

TSharedRef<SWidget> SPrismGradientPanel::MakeStopsHeading()
{
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFontBold())
			.Text(LOCTEXT("Stops", "Stops"))
			.ToolTipText(LOCTEXT("StopsTip", "Click a row to select its stop, Shift+click for several rows, Ctrl+click to add or remove one. Ctrl+C copies the selected stops (every stop without a selection), Ctrl+V adds the copied ones, also from another gradient, Ctrl+D duplicates and Delete removes them. A right click has the same and more."))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.IsEnabled_Lambda([View = View]()
			{
				const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
				return Session.IsValid() && Session->CanEdit();
			})
			[
				PrismRowParts::MakeIconButton(FAppStyle::GetBrush("Icons.Plus"),
					LOCTEXT("AddStopTip", "Adds a stop in the middle of the widest gap, with the colour the gradient already has there"), [View = View]()
					{
						if (const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin())
						{
							Session->AddStop();
						}
					})
			]
		];
}

TSharedRef<SWidget> SPrismGradientPanel::MakeCustomPage(const TSharedRef<FPrismGradientEditSession>& InSession)
{
	using namespace PrismGradientPanelPrivate;
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f)
		[
			SNew(SPrismGradientSource, InSession)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f)
		[
			SNew(STextBlock)
			.AutoWrapText(true)
			.Text(LOCTEXT("MultipleValuesNote", "The selected objects have different gradients. Select one of them to edit its gradient."))
			.Visibility_Lambda([View = View]()
			{
				const TSharedPtr<FPrismGradientEditSession> Session = View->Session.Pin();
				return Session.IsValid() && Session->HasMultipleValues() ? EVisibility::Visible : EVisibility::Collapsed;
			})
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			SNew(SPrismGradientShapeBar, InSession)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			SNew(SPrismGradientStrip, InSession->GetModel())
			.View(View)
			.OnMenu(StopList.ToSharedRef(), &SPrismGradientStopList::OpenMenu)
			.ToolTipText(LOCTEXT("StripTip", "Click to add a stop, drag one to move it, double-click it to pick its colour. Delete removes the selected ones."))
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap * 0.5f)
		[
			MakeStopsHeading()
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				StopList.ToSharedRef()
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator).Thickness(1.f)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin * 0.5f, Gap * 0.5f)
		[
			SNew(SPrismGradientFooter, InSession)
		];
}

FReply SPrismGradientPanel::OnKeyDown(const FGeometry&, const FKeyEvent& InKeyEvent)
{
	const bool bHandled = Commands->ProcessCommandBindings(InKeyEvent) || (ShowsStops() && StopCommands->ProcessCommandBindings(InKeyEvent));
	return bHandled ? FReply::Handled() : FReply::Unhandled();
}

void SPrismGradientPanel::OnStopsChanged()
{
	StopList->Refresh();
	if (SolidPage.IsValid())
	{
		SolidPage->Refresh();
	}
}

#undef LOCTEXT_NAMESPACE
