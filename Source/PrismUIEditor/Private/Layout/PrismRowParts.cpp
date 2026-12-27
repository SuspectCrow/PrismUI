#include "Layout/PrismRowParts.h"

#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IDetailPropertyRow.h"
#include "Layout/PrismNumberBox.h"
#include "PrismEditorStyle.h"
#include "PropertyHandle.h"
#include "Styling/AppStyle.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismDragEdit.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace PrismRowPartsPrivate
{
	constexpr float IconSize = 14.f;
	constexpr float ButtonPadding = 3.f;
	constexpr float Gap = 5.f;
	constexpr float NumberWidth = 58.f;
	constexpr float TrackHeight = 3.f;
	constexpr float PercentStep = 0.01f;
	constexpr float MinValueWidth = 180.f;
	constexpr int32 MarkFontSize = 7;

	const FSlateBrush* GetButtonBrush(bool bOn)
	{
		return bOn ? PrismEditorStyle::GetBrush(PrismEditorStyle::ButtonOn) : FAppStyle::GetNoBrush();
	}

	FSlateColor GetButtonColor(bool bOn)
	{
		return bOn ? FSlateColor(PrismEditorStyle::ChipText) : FSlateColor::UseForeground();
	}

	/** The box of a float property, each drag one undo step. */
	FPrismNumberBoxArgs MakeArgs(const TSharedRef<IPropertyHandle>& Number);

	TSharedRef<SWidget> MakeButton(TAttribute<const FSlateBrush*> Icon, TAttribute<FSlateColor> Color, const FText& Tooltip, TFunction<void()> OnClick)
	{
		return SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ContentPadding(FMargin(ButtonPadding))
			.ToolTipText(Tooltip)
			.OnClicked_Lambda([OnClick = MoveTemp(OnClick)]()
			{
				OnClick();
				return FReply::Handled();
			})
			[
				SNew(SImage)
				.Image(MoveTemp(Icon))
				.DesiredSizeOverride(FVector2D(IconSize))
				.ColorAndOpacity(MoveTemp(Color))
			];
	}
}

void SPrismLazy::Construct(const FArguments&, TFunction<TSharedRef<SWidget>()> InMake)
{
	Make = MoveTemp(InMake);
	bHasCustomPrepass = true;
}

bool SPrismLazy::CustomPrepass(float)
{
	if (Make)
	{
		const TFunction<TSharedRef<SWidget>()> Once = MoveTemp(Make);
		Make = nullptr;
		ChildSlot[Once()];
	}
	return true;
}

TSharedRef<SWidget> PrismRowParts::MakeIconButton(TAttribute<const FSlateBrush*> Icon, const FText& Tooltip, TFunction<void()> OnClick, TFunction<bool()> IsLit)
{
	using namespace PrismRowPartsPrivate;
	const auto IsOn = [IsLit = MoveTemp(IsLit)]() { return IsLit && IsLit(); };
	return SNew(SBorder)
		.BorderImage_Lambda([IsOn]() { return GetButtonBrush(IsOn()); })
		.Padding(0.f)
		[
			MakeButton(MoveTemp(Icon), TAttribute<FSlateColor>::CreateLambda([IsOn]() { return GetButtonColor(IsOn()); }), Tooltip, MoveTemp(OnClick))
		];
}

TSharedRef<SWidget> PrismRowParts::MakeDeleteButton(const FText& Tooltip, TFunction<void()> OnClick)
{
	return PrismRowPartsPrivate::MakeButton(FAppStyle::GetBrush("Icons.Delete"), FSlateColor::UseSubduedForeground(), Tooltip, MoveTemp(OnClick));
}

TSharedRef<SWidget> PrismRowParts::MakeSegments(const TArray<FText>& Names, TFunction<TOptional<int32>()> Get, TFunction<void(int32)> Set)
{
	using namespace PrismRowPartsPrivate;
	const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < Names.Num(); ++Index)
	{
		const auto IsOn = [Get, Index]() { return Get() == Index; };
		Row->AddSlot().AutoWidth()
		[
			SNew(SBorder)
			.BorderImage_Lambda([IsOn]() { return GetButtonBrush(IsOn()); })
			.Padding(0.f)
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "SimpleButton")
				.ContentPadding(FMargin(8.f, 2.f))
				.OnClicked_Lambda([IsOn, Set, Index]()
				{
					if (!IsOn())
					{
						Set(Index);
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text(Names[Index])
					.Font(IDetailLayoutBuilder::GetDetailFont())
					.ColorAndOpacity_Lambda([IsOn]() { return IsOn() ? FSlateColor(PrismEditorStyle::ChipText) : FSlateColor::UseSubduedForeground(); })
				]
			]
		];
	}
	return SNew(SBox)
		.HAlign(HAlign_Left)
		[
			SNew(SBorder)
			.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::Field))
			.Padding(1.f)
			[
				Row
			]
		];
}

TSharedRef<SWidget> PrismRowParts::MakeEnumSegments(const TSharedRef<IPropertyHandle>& Enum, const TArray<FText>& Names)
{
	return MakeSegments(Names,
		[Enum]()
		{
			uint8 Value = 0;
			return Enum->GetValue(Value) == FPropertyAccess::Success ? TOptional<int32>(Value) : TOptional<int32>();
		},
		[Enum](int32 Index) { Enum->SetValue(static_cast<uint8>(Index)); });
}

FPrismNumberBoxArgs PrismRowPartsPrivate::MakeArgs(const TSharedRef<IPropertyHandle>& Number)
{
	const TSharedRef<FPrismDragEdit> Edit = MakeShared<FPrismDragEdit>(Number);
	FPrismNumberBoxArgs Args;
	Args.Tooltip = Number->GetToolTipText();
	Args.Hint = NSLOCTEXT("PrismRowParts", "Mixed", "Mixed");
	Args.Value = TAttribute<TOptional<float>>::CreateLambda([Number]() { return PrismNumberBox::Read(*Number); });
	Args.Begin = [Edit]() { Edit->Begin(); };
	Args.End = [Edit]() { Edit->End(); };
	Args.Set = [Edit](float Value) { Edit->Set(LexToString(Value)); };
	return Args;
}

TSharedRef<SWidget> PrismRowParts::MakeNumber(const TSharedRef<IPropertyHandle>& Number, TOptional<float> Min, TSharedPtr<SWidget> Lead)
{
	FPrismNumberBoxArgs Args = PrismRowPartsPrivate::MakeArgs(Number);
	Args.Lead = MoveTemp(Lead);
	Args.Min = Min;
	return PrismNumberBox::Make(MoveTemp(Args));
}

TSharedRef<SWidget> PrismRowParts::MakeSlider(const TSharedRef<IPropertyHandle>& Number, const FPrismSliderArgs& Args)
{
	FPrismNumberBoxArgs Box = PrismRowPartsPrivate::MakeArgs(Number);
	Box.Min = Args.Min < 0.f ? TOptional<float>() : Args.Min;
	return MakeSlider(MoveTemp(Box), Args);
}

TSharedRef<SWidget> PrismRowParts::MakeSlider(FPrismNumberBoxArgs&& Number, const FPrismSliderArgs& Args)
{
	using namespace PrismRowPartsPrivate;
	const float Step = Args.bPercent ? PercentStep : Args.Step;
	const auto GetShare = [Value = Number.Value, Min = Args.Min, Max = Args.Max]()
	{
		return FMath::Clamp(FMath::GetRangePct(Min, Max, Value.Get().Get(Min)), 0.f, 1.f);
	};
	const auto MakeShare = [](TAttribute<float> Share, const TSharedRef<SWidget>& First, const TSharedRef<SWidget>& Rest)
	{
		const TAttribute<float> Other = TAttribute<float>::CreateLambda([Share]() { return 1.f - Share.Get(); });
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(MoveTemp(Share))[First]
			+ SHorizontalBox::Slot().FillWidth(Other)[Rest];
	};
	const auto MakeBar = [](const FLinearColor& Color)
	{
		return SNew(SBox)
			.HeightOverride(TrackHeight)
			[
				SNew(SImage)
				.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::Solid))
				.ColorAndOpacity(Color)
			];
	};

	const TSharedRef<SOverlay> Track = SNew(SOverlay)
		+ SOverlay::Slot()
		.VAlign(VAlign_Center)
		[
			MakeShare(TAttribute<float>::CreateLambda(GetShare), MakeBar(PrismEditorStyle::Purple), MakeBar(PrismEditorStyle::Track))
		]
		+ SOverlay::Slot()
		.VAlign(VAlign_Center)
		[
			SNew(SSlider)
			.Style(&PrismEditorStyle::GetBareSliderStyle())
			.ToolTipText(Number.Tooltip)
			.IndentHandle(false)
			.Value_Lambda(GetShare)
			.OnMouseCaptureBegin_Lambda([Begin = Number.Begin]() { Begin(); })
			.OnMouseCaptureEnd_Lambda([End = Number.End]() { End(); })
			.OnValueChanged_Lambda([Set = Number.Set, Step, Min = Args.Min, Max = Args.Max](float Share)
			{
				Set(FMath::GridSnap(FMath::Lerp(Min, Max, Share), Step));
			})
		];
	const TSharedRef<SVerticalBox> Slider = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()[Track];
	if (Args.Mark.IsSet())
	{
		const float Share = FMath::GetRangePct(Args.Min, Args.Max, *Args.Mark);
		Slider->AddSlot().AutoHeight()
		[
			MakeShare(Share, SNew(SSpacer), SNew(STextBlock)
				.Text(Args.MarkName)
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", MarkFontSize))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground()))
		];
	}

	const auto MakeBox = [&Number, bPercent = Args.bPercent]() -> TSharedRef<SWidget>
	{
		if (!bPercent)
		{
			return PrismNumberBox::Make(MoveTemp(Number));
		}
		FPrismPercentBoxArgs Percent;
		Percent.Value = Number.Value;
		Percent.Tooltip = Number.Tooltip;
		Percent.Begin = Number.Begin;
		Percent.End = Number.End;
		Percent.Set = Number.Set;
		return PrismColorValue::MakePercentBox(MoveTemp(Percent));
	};
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			Slider
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(Gap + Gap, 0.f, 0.f, 0.f)
		[
			SNew(SBox)
			.WidthOverride(NumberWidth)
			[
				MakeBox()
			]
		];
}

TSharedRef<SWidget> PrismRowParts::MakeTitle(const FText& Title)
{
	return SNew(STextBlock)
		.Text(Title)
		.Font(IDetailLayoutBuilder::GetDetailFontBold());
}

IDetailPropertyRow& PrismRowParts::AddRow(IDetailChildrenBuilder& Builder, const TSharedRef<IPropertyHandle>& Handle, const TSharedRef<SWidget>& Value, const FText& Name)
{
	IDetailPropertyRow& Row = Builder.AddProperty(Handle);
	if (!Name.IsEmpty())
	{
		// Before the name's widget is made, and for the search.
		Row.DisplayName(Name);
	}
	Row.CustomWidget()
	.NameContent()
	[
		Handle->CreatePropertyNameWidget()
	]
	.ValueContent()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Center)
	.MinDesiredWidth(PrismRowPartsPrivate::MinValueWidth)
	[
		Value
	];
	return Row;
}
