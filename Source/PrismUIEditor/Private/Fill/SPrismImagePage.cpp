#include "Fill/SPrismImagePage.h"

#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "DetailLayoutBuilder.h"
#include "Engine/Texture.h"
#include "Fill/PrismFillEdit.h"
#include "Fill/PrismFillRows.h"
#include "PropertyCustomizationHelpers.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismShape.h"
#include "Styling/AppStyle.h"
#include "Tokens/PrismTokenField.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismImagePagePrivate
{
	constexpr float PreviewHeight = 180.f;
	constexpr float PreviewMargin = 14.f;
	/** The checkerboard is a background here, not the picture. */
	const FLinearColor Checker(0.12f, 0.12f, 0.12f, 1.f);
}

void SPrismFillPreview::Construct(const FArguments&, const TSharedRef<FPrismFillEdit>& InFill)
{
	using namespace PrismImagePagePrivate;
	Fill = InFill;
	ChildSlot
	[
		SNew(SOverlay)
		.Clipping(EWidgetClipping::ClipToBounds)
		+ SOverlay::Slot()
		[
			SNew(SImage).Image(FAppStyle::GetBrush("Checkerboard")).ColorAndOpacity(Checker)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		.Padding(PreviewMargin)
		[
			SNew(SScaleBox)
			.Stretch(EStretch::ScaleToFit)
			.StretchDirection(EStretchDirection::DownOnly)
			[
				SNew(SBox)
				.WidthOverride_Lambda([this]() { return FOptionalSize(static_cast<float>(Fill->GetShapeSize().X)); })
				.HeightOverride_Lambda([this]() { return FOptionalSize(static_cast<float>(Fill->GetShapeSize().Y)); })
				[
					SAssignNew(Shape, SPrismShape)
				]
			]
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.Text(LOCTEXT("NoImage", "Click to pick a texture"))
			.Visibility_Lambda([this]() { return Fill->GetImage() ? EVisibility::Collapsed : EVisibility::HitTestInvisible; })
		]
	];
	Update();
}

void SPrismFillPreview::Tick(const FGeometry&, const double, const float)
{
	Update();
}

void SPrismFillPreview::Update()
{
	FPrismShapeDesc Desc;
	FPrismPaint Paint;
	const FPrismFill* Now = Fill->GetFill();
	if (Now && Now->Type == EPrismFillType::Image)
	{
		FPrismFill Shown = *Now;
		// Hidden or faint, the layer still has a picture to set up.
		Shown.bVisible = true;
		Shown.Opacity = 1.f;
		if (Shown.Resolve(&Fill->GetColorField()->GetTheme(), Paint))
		{
			Desc.Fills.Add(MoveTemp(Paint));
		}
	}
	Shape->SetShape(Desc);
}

TSharedRef<SWidget> SPrismImagePage::MakePreview(const TSharedRef<FPrismFillEdit>& Fill)
{
	const TSharedRef<SComboButton> Button = SNew(SComboButton)
		.ButtonStyle(FAppStyle::Get(), "NoBorder")
		.ContentPadding(0.f)
		.HasDownArrow(false)
		.ToolTipText(LOCTEXT("PreviewTip", "The image as the shape shows it, in the size the widget has in the designer. Click to pick a texture."))
		.ButtonContent()
		[
			SNew(SBox)
			.HeightOverride(PrismImagePagePrivate::PreviewHeight)
			[
				SNew(SPrismFillPreview, Fill)
			]
		];
	Button->SetOnGetMenuContent(FOnGetContent::CreateLambda([Fill, Weak = TWeakPtr<SComboButton>(Button)]()
	{
		const auto Close = [Weak]()
		{
			if (const TSharedPtr<SComboButton> Open = Weak.Pin())
			{
				Open->SetIsOpen(false);
			}
		};
		return PropertyCustomizationHelpers::MakeAssetPickerWithMenu(FAssetData(Fill->GetMaterial() ? nullptr : Fill->GetImage()), /*AllowClear*/ false,
			{ UTexture::StaticClass() }, TArray<UFactory*>(), FOnShouldFilterAsset(),
			FOnAssetSelected::CreateLambda([Fill, Close](const FAssetData& Asset)
			{
				Close();
				Fill->SetImage(Asset.GetAsset());
			}),
			FSimpleDelegate::CreateLambda(Close));
	}));
	return Button;
}

void SPrismImagePage::Construct(const FArguments&, const TSharedRef<FPrismFillEdit>& Fill)
{
	using namespace PrismImagePagePrivate;
	using namespace PrismFillRows;
	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			MakePreview(Fill)
		]
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f)
		[
			MakeRow(LOCTEXT("Texture", "Texture"),
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UTexture::StaticClass())
				.DisplayThumbnail(false)
				.ObjectPath_Lambda([Fill]()
				{
					const UObject* Image = Fill->GetMaterial() ? nullptr : Fill->GetImage();
					return Image ? Image->GetPathName() : FString();
				})
				.OnObjectChanged_Lambda([Fill](const FAssetData& Asset) { Fill->SetImage(Asset.GetAsset()); }),
				EVisibility::Visible, LOCTEXT("TextureTip", "The texture to draw. A new one sets the tile size to its own size."))
		]
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			MakePlacement(Fill)
		]
	];
}

#undef LOCTEXT_NAMESPACE
