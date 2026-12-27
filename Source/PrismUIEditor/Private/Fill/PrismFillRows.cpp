#include "Fill/PrismFillRows.h"

#include "Core/PrismTypes.h"
#include "DetailLayoutBuilder.h"
#include "Fill/PrismFillEdit.h"
#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "Layout/PrismSides.h"
#include "Layout/PrismSidesRow.h"
#include "PropertyHandle.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismFillRowsPrivate
{
	constexpr float NameWidth = 100.f;
	constexpr float ControlGap = 6.f;
	/** Smaller tiles are only noise, and cost a quad each. */
	constexpr float SmallestTile = 1.f;

	TSharedRef<SWidget> MakeTileSide(const TSharedRef<FPrismFillEdit>& Fill, bool bHeight)
	{
		const FText Letter = bHeight ? LOCTEXT("TileHeight", "H") : LOCTEXT("TileWidth", "W");
		FPrismNumberBoxArgs Args;
		Args.Lead = SNew(STextBlock).Text(Letter).Font(IDetailLayoutBuilder::GetDetailFont()).ColorAndOpacity(FSlateColor::UseSubduedForeground());
		Args.Tooltip = bHeight ? LOCTEXT("TileHeightTip", "The height of one tile") : LOCTEXT("TileWidthTip", "The width of one tile");
		Args.Min = SmallestTile;
		Args.Value = TAttribute<TOptional<float>>::CreateLambda([Fill, bHeight]()
		{
			const FVector2D Size = Fill->GetImageSize();
			return TOptional<float>(static_cast<float>(bHeight ? Size.Y : Size.X));
		});
		Args.Begin = [Fill]() { Fill->BeginImageSize(); };
		Args.End = [Fill]() { Fill->EndImageSize(); };
		Args.Set = [Fill, bHeight](float Number)
		{
			FVector2D Size = Fill->GetImageSize();
			(bHeight ? Size.Y : Size.X) = Number;
			Fill->SetImageSize(Size);
		};
		return PrismNumberBox::Make(MoveTemp(Args));
	}
}

TSharedRef<SWidget> PrismFillRows::MakeRow(const FText& Name, const TSharedRef<SWidget>& Control, TAttribute<EVisibility> Visibility, const FText& Tooltip)
{
	return SNew(SHorizontalBox)
		.Visibility(MoveTemp(Visibility))
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(PrismFillRowsPrivate::NameWidth)
			.Padding(0.f, 4.f, PrismFillRowsPrivate::ControlGap, 4.f)
			[
				SNew(STextBlock)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
				.Text(Name)
				.ToolTipText(Tooltip.IsEmpty() ? Name : Tooltip)
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		.Padding(0.f, 4.f)
		[
			Control
		];
}

TSharedRef<SWidget> PrismFillRows::MakePlacement(const TSharedRef<FPrismFillEdit>& Fill)
{
	using namespace PrismFillRowsPrivate;
	const auto ShowFor = [Fill](EPrismImageFit Fit)
	{
		return TAttribute<EVisibility>::CreateLambda([Fill, Fit]()
		{
			const FPrismFill* Shown = Fill->GetFill();
			return Shown && Shown->ImageFit == Fit ? EVisibility::Visible : EVisibility::Collapsed;
		});
	};
	const TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakeRow(LOCTEXT("Fit", "Fit"), PrismRowParts::MakeEnumSegments(Fill->GetImageFit(),
				{ LOCTEXT("FitFill", "Fill"), LOCTEXT("FitFit", "Fit"), LOCTEXT("FitStretch", "Stretch"), LOCTEXT("FitTile", "Tile"), LOCTEXT("FitSlice", "9-Slice") }),
				EVisibility::Visible, Fill->GetImageFit()->GetToolTipText())
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			MakeRow(LOCTEXT("TileSize", "Tile Size"),
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, ControlGap, 0.f)[MakeTileSide(Fill, false)]
				+ SHorizontalBox::Slot().FillWidth(1.f)[MakeTileSide(Fill, true)],
				ShowFor(EPrismImageFit::Tile), LOCTEXT("TileSizeTip", "The size of one tile, the image's Image Size"))
		];
	if (const TSharedPtr<FPrismSides> Slices = FPrismSides::Make(Fill->GetSlice()))
	{
		Rows->AddSlot()
		.AutoHeight()
		[
			MakeRow(LOCTEXT("Slice", "Slice"), PrismSidesRow::MakeFour(Slices.ToSharedRef(), EPrismSidesLook::Sides, 0.f), ShowFor(EPrismImageFit::NineSlice),
				Fill->GetSlice()->GetToolTipText())
		];
	}
	Rows->AddSlot()
	.AutoHeight()
	[
		MakeRow(LOCTEXT("Tint", "Tint"), PrismTokenParts::MakeRow(Fill->GetColorField(), MakeHexBox(Fill), PrismColorValue::MakePercentBox(Fill->GetColorOpacity())),
			EVisibility::Visible, LOCTEXT("TintTip", "Multiplies the image's colours: white leaves them as they are"))
	];
	return Rows;
}

TSharedRef<SWidget> PrismFillRows::MakeHexBox(const TSharedRef<FPrismFillEdit>& Fill)
{
	FPrismColorBoxArgs Args;
	Args.Color = TAttribute<TOptional<FLinearColor>>::CreateLambda([Fill]() { return Fill->GetColor(); });
	Args.Set = [Fill](const FLinearColor& Typed) { Fill->SetColor(Typed); };
	Args.Pick = [Fill](const TSharedRef<SWidget>& Parent)
	{
		FPrismColorPickerArgs Picker;
		Picker.Color = Fill->GetColor().Get(FLinearColor::White);
		Picker.Begin = [Fill]() { Fill->BeginColor(); };
		Picker.Set = [Fill](const FLinearColor& Color) { Fill->SetColor(Color); };
		Picker.End = [Fill]() { Fill->EndColor(); };
		PrismColorValue::OpenPicker(MoveTemp(Picker), Parent);
	};
	return PrismColorValue::MakeColorBox(MoveTemp(Args));
}

#undef LOCTEXT_NAMESPACE
