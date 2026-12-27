#include "Fill/SPrismMaterialGallery.h"

#include "AssetThumbnail.h"
#include "DetailLayoutBuilder.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Fill/PrismFillEdit.h"
#include "Fill/PrismFillRows.h"
#include "Fill/PrismUIMaterials.h"
#include "Materials/MaterialInterface.h"
#include "PrismEditorStyle.h"
#include "ThumbnailRendering/ThumbnailManager.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismMaterialGalleryPrivate
{
	/** Four of them and their gaps are as wide as the window opens. */
	constexpr float PictureSize = 86.f;
	constexpr float Frame = 2.f;
	constexpr float TileGap = 6.f;
	/** Drawn larger than it is shown, for a sharp picture on a scaled display. */
	constexpr uint32 Resolution = 128;
}

void SPrismMaterialGallery::Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& InFill)
{
	using namespace PrismMaterialGalleryPrivate;
	using namespace PrismFillRows;
	Fill = InFill;
	const auto MakeHeading = [](const FText& Text)
	{
		return SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFontBold()).ColorAndOpacity(FSlateColor::UseSubduedForeground()).Text(Text);
	};
	const auto MakeBox = [](FGroup& Group)
	{
		return SAssignNew(Group.Box, SWrapBox).UseAllottedSize(true).InnerSlotPadding(FVector2D(TileGap, TileGap));
	};

	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			SNew(SSearchBox)
			.HintText(LOCTEXT("SearchMaterials", "Search materials"))
			.OnTextChanged_Lambda([this](const FText& Text) { Search(Text.ToString()); })
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot().Padding(Margin, 0.f, Margin, TileGap)[MakeHeading(LOCTEXT("PrismMaterials", "Prism"))]
			+ SScrollBox::Slot().Padding(Margin, 0.f, Margin, Gap)[MakeBox(Prism)]
			+ SScrollBox::Slot().Padding(Margin, 0.f, Margin, TileGap)[MakeHeading(LOCTEXT("ProjectMaterials", "Project"))]
			+ SScrollBox::Slot().Padding(Margin, 0.f, Margin, Gap)[MakeBox(Project)]
			+ SScrollBox::Slot()
			.Padding(Margin, 0.f, Margin, Gap)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.Text(LOCTEXT("NoProjectMaterials", "The project's materials whose Material Domain is User Interface are listed here."))
				.Visibility_Lambda([this]() { return Project.Entries.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakeFooter(InArgs._OnEdit)
		]
	];
	AddGroup(Prism, PrismUIMaterials::FindNoises(), true);
	AddGroup(Project, PrismUIMaterials::FindProjectMaterials(), false);
	Search(FString());
	LoadAll();
}

TSharedRef<SWidget> SPrismMaterialGallery::MakeFooter(const FSimpleDelegate& OnEdit) const
{
	using namespace PrismFillRows;
	return SNew(SVerticalBox)
		.Visibility_Lambda([this]() { return Fill->GetMaterial() ? EVisibility::SelfHitTestInvisible : EVisibility::Collapsed; })
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator).Thickness(1.f)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(Margin, Gap)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				.Text_Lambda([this]()
				{
					const UMaterialInterface* Material = Fill->GetMaterial();
					return Material ? FText::FromString(Material->GetName()) : FText::GetEmpty();
				})
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(Gap, 0.f, 0.f, 0.f)
			[
				SNew(SButton)
				.Text(LOCTEXT("EditMaterial", "Edit"))
				.ToolTipText(LOCTEXT("EditMaterialTip", "Opens the Custom page: the settings of this material and how it lies on the shape"))
				.OnClicked_Lambda([OnEdit]()
				{
					OnEdit.ExecuteIfBound();
					return FReply::Handled();
				})
			]
		];
}

void SPrismMaterialGallery::LoadAll()
{
	TArray<FSoftObjectPath> Missing;
	for (const FGroup* Group : { &Prism, &Project })
	{
		for (const FEntry& Entry : Group->Entries)
		{
			if (!Entry.Asset.IsAssetLoaded())
			{
				Missing.Add(Entry.Asset.GetSoftObjectPath());
			}
		}
	}
	if (Missing.IsEmpty())
	{
		return;
	}
	Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Missing, FStreamableDelegate::CreateSPLambda(this, [this, Missing]()
	{
		for (const FGroup* Group : { &Prism, &Project })
		{
			for (const FEntry& Entry : Group->Entries)
			{
				if (Missing.Contains(Entry.Asset.GetSoftObjectPath()))
				{
					Entry.Thumbnail->RefreshThumbnail();
				}
			}
		}
	}));
}

void SPrismMaterialGallery::AddGroup(FGroup& Group, const TArray<FAssetData>& Assets, bool bPrism)
{
	using namespace PrismMaterialGalleryPrivate;
	for (const FAssetData& Asset : Assets)
	{
		FEntry& Entry = Group.Entries.AddDefaulted_GetRef();
		Entry.Asset = Asset;
		Entry.Name = bPrism ? PrismUIMaterials::GetNoiseName(Asset) : FText::FromName(Asset.AssetName);
		Entry.Thumbnail = MakeShared<FAssetThumbnail>(Asset, Resolution, Resolution, UThumbnailManager::Get().GetSharedThumbnailPool());
		Entry.Tile = MakeTile(Entry);
	}
}

void SPrismMaterialGallery::Search(const FString& Text)
{
	TArray<FString> Words;
	Text.ParseIntoArrayWS(Words);
	Show(Prism, Words);
	Show(Project, Words);
}

void SPrismMaterialGallery::Show(FGroup& Group, const TArray<FString>& Words)
{
	Group.Box->ClearChildren();
	Group.Shown.Reset();
	for (const FEntry& Entry : Group.Entries)
	{
		// Also by the asset's own name: "noise" finds them all.
		const FString Name = Entry.Name.ToString() + TEXT(" ") + Entry.Asset.AssetName.ToString();
		if (!Words.ContainsByPredicate([&Name](const FString& Word) { return !Name.Contains(Word); }))
		{
			Group.Shown.Add(Entry.Asset);
			Group.Box->AddSlot()[Entry.Tile.ToSharedRef()];
		}
	}
}

TArray<FAssetData> SPrismMaterialGallery::GetShown() const
{
	TArray<FAssetData> Shown = Prism.Shown;
	Shown.Append(Project.Shown);
	return Shown;
}

void SPrismMaterialGallery::Choose(const FAssetData& Asset)
{
	if (UMaterialInterface* Material = Cast<UMaterialInterface>(Asset.GetAsset()))
	{
		Fill->SetImage(Material);
	}
}

TSharedRef<SWidget> SPrismMaterialGallery::MakeTile(const FEntry& Entry)
{
	using namespace PrismMaterialGalleryPrivate;
	FAssetThumbnailConfig Config;
	Config.bAllowHintText = false;
	Config.ThumbnailLabel = EThumbnailLabel::NoLabel;
	Config.bAllowRealTimeOnHovered = false;
	Config.ShowAssetColor = false;
	return SNew(SBox)
		.WidthOverride(PictureSize)
		.ToolTipText(FText::Format(LOCTEXT("MaterialTip", "Draws the fill with {0}"), FText::FromName(Entry.Asset.PackageName)))
		.Cursor(EMouseCursor::Hand)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::RoundBox))
				.BorderBackgroundColor_Lambda([this, Path = Entry.Asset.GetSoftObjectPath()]()
				{
					const UObject* Current = Fill->GetImage();
					return Current && FSoftObjectPath(Current) == Path ? PrismEditorStyle::Purple : FLinearColor::Transparent;
				})
				.Padding(Frame)
				.OnMouseButtonDown_Lambda([this, Asset = Entry.Asset](const FGeometry&, const FPointerEvent& Event)
				{
					if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
					{
						return FReply::Unhandled();
					}
					Choose(Asset);
					return FReply::Handled();
				})
				[
					SNew(SBox)
					.HeightOverride(PictureSize - Frame - Frame)
					// The picture has a click of its own, which would open the asset.
					.Visibility(EVisibility::HitTestInvisible)
					[
						Entry.Thumbnail->MakeThumbnailWidget(Config)
					]
				]
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(Frame, Frame, 0.f, 0.f)
			[
				SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFont()).OverflowPolicy(ETextOverflowPolicy::Ellipsis).Text(Entry.Name)
			]
		];
}

#undef LOCTEXT_NAMESPACE
