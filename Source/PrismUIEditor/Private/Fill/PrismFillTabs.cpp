#include "Fill/PrismFillTabs.h"

#include "DetailLayoutBuilder.h"
#include "Fill/PrismFillEdit.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismFillTabsPrivate
{
	constexpr float IconSize = 14.f;
	constexpr float Gap = 6.f;
	const FMargin TabPadding(8.f, 4.f);

	TSharedRef<SWidget> MakeTab(const TSharedRef<FPrismFillEdit>& Fill, EPrismFillTab Tab, const FText& Name, const FText& Tooltip)
	{
		const auto GetColor = [Fill, Tab]() { return Fill->GetTab() == Tab ? FSlateColor(PrismEditorStyle::ChipText) : FSlateColor::UseSubduedForeground(); };
		return SNew(SBorder)
			.BorderImage_Lambda([Fill, Tab]() { return Fill->GetTab() == Tab ? PrismEditorStyle::GetBrush(PrismEditorStyle::ButtonOn) : FAppStyle::GetNoBrush(); })
			.Padding(0.f)
			.Visibility_Lambda([Fill, Tab]() { return Fill->HasTab(Tab) ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(TabPadding)
				.ToolTipText(Tooltip)
				.OnClicked_Lambda([Fill, Tab]()
				{
					Fill->SetTab(Tab);
					return FReply::Handled();
				})
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(0.f, 0.f, Gap, 0.f)
					[
						SNew(SImage)
						.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::FillKinds[static_cast<int32>(Tab)]))
						.DesiredSizeOverride(FVector2D(IconSize))
						.ColorAndOpacity_Lambda(GetColor)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFont()).ColorAndOpacity_Lambda(GetColor).Text(Name)
					]
				]
			];
	}
}

TSharedRef<SWidget> PrismFillTabs::Make(const TSharedRef<FPrismFillEdit>& Fill)
{
	using namespace PrismFillTabsPrivate;
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()[MakeTab(Fill, EPrismFillTab::Solid, LOCTEXT("Solid", "Solid"), LOCTEXT("SolidTip", "One colour, typed by hand or a token of the theme"))]
		+ SHorizontalBox::Slot().AutoWidth()[MakeTab(Fill, EPrismFillTab::Gradient, LOCTEXT("Gradient", "Gradient"), LOCTEXT("GradientTip", "Colours that run into each other"))]
		+ SHorizontalBox::Slot().AutoWidth()[MakeTab(Fill, EPrismFillTab::Image, LOCTEXT("Image", "Image"), LOCTEXT("ImageTip", "A texture. The fill changes when you pick one."))]
		+ SHorizontalBox::Slot().AutoWidth()[MakeTab(Fill, EPrismFillTab::Material, LOCTEXT("Material", "Material"),
			LOCTEXT("MaterialTip", "A User Interface material, such as Prism's noises. The fill changes when you pick one."))];
}

#undef LOCTEXT_NAMESPACE
