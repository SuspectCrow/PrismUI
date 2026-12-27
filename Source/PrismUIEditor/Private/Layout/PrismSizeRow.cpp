#include "Layout/PrismSizeRow.h"

#include "DetailLayoutBuilder.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "Layout/PrismSizeLimits.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismSizeRow"

namespace PrismSizeRowPrivate
{
	constexpr float ArrowSize = 10.f;
	constexpr float Gap = 5.f;
	/** Every row keeps this much at its end, so that the boxes of all rows line up. */
	constexpr float EndWidth = 25.f;
	constexpr float MinRatio = 0.01f;
	constexpr float UnusedOpacity = 0.4f;

	/** One side: its three limits, and which icon of a pair is its own. */
	struct FAxis
	{
		EPrismSizeLimit Fixed;
		EPrismSizeLimit Min;
		EPrismSizeLimit Max;
		int32 Icon;
	};
	constexpr FAxis Axes[] =
	{
		{ EPrismSizeLimit::Width, EPrismSizeLimit::MinWidth, EPrismSizeLimit::MaxWidth, 0 },
		{ EPrismSizeLimit::Height, EPrismSizeLimit::MinHeight, EPrismSizeLimit::MaxHeight, 1 },
	};

	TSharedRef<SWidget> MakeLetter(const FText& Letter)
	{
		return SNew(STextBlock)
			.Text(Letter)
			.Font(IDetailLayoutBuilder::GetDetailFont())
			.ColorAndOpacity(FSlateColor::UseSubduedForeground());
	}

	TSharedRef<SWidget> MakeBox(const TSharedRef<FPrismSizeLimits>& Limits, EPrismSizeLimit Limit, TSharedPtr<SWidget> Lead, const FText& Off, const FText& Tooltip, TSharedPtr<SWidget> Trail, float Min)
	{
		FPrismNumberBoxArgs Args;
		Args.Lead = MoveTemp(Lead);
		Args.Trail = MoveTemp(Trail);
		Args.Tooltip = Tooltip;
		Args.Min = Min;
		Args.Value = TAttribute<TOptional<float>>::CreateLambda([Limits, Limit]() { return Limits->GetNumber(Limit); });
		Args.Hint = TAttribute<FText>::CreateLambda([Limits, Limit, Off]()
		{
			return Limits->IsOnAnywhere(Limit) ? LOCTEXT("Several", "Multiple Values") : Off;
		});
		Args.Begin = [Limits]() { Limits->BeginDrag(); };
		Args.End = [Limits]() { Limits->EndDrag(); };
		Args.Set = [Limits, Limit](float Number) { Limits->Set(Limit, Number); };
		return PrismNumberBox::Make(MoveTemp(Args));
	}

	/** Looks disabled while the limit is off, but takes a number: typing one turns the limit on. */
	TSharedRef<SWidget> DimUnused(const TSharedRef<FPrismSizeLimits>& Limits, EPrismSizeLimit Limit, const TSharedRef<SWidget>& Box)
	{
		return SNew(SBorder)
			.BorderImage(FAppStyle::GetNoBrush())
			.Padding(0.f)
			.ColorAndOpacity_Lambda([Limits, Limit, Weak = TWeakPtr<SWidget>(Box)]()
			{
				const TSharedPtr<SWidget> Shown = Weak.Pin();
				const bool bUsed = Limits->IsOnAnywhere(Limit) || (Shown.IsValid() && Shown->HasFocusedDescendants());
				return FLinearColor(1.f, 1.f, 1.f, bUsed ? 1.f : UnusedOpacity);
			})
			[
				Box
			];
	}

	/** Two boxes and what stands at the end of the row. */
	TSharedRef<SWidget> MakeLine(const TSharedRef<FPrismSizeLimits>& Limits, const TSharedRef<SWidget>& First, TSharedPtr<SWidget> Second, const TSharedRef<SWidget>& End)
	{
		const TSharedRef<SHorizontalBox> Line = SNew(SHorizontalBox)
			.IsEnabled_Lambda([Limits]() { return Limits->CanEdit(); });
		Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[First];
		if (Second.IsValid())
		{
			Line->AddSlot().FillWidth(1.f).VAlign(VAlign_Center).Padding(Gap, 0.f, 0.f, 0.f)[Second.ToSharedRef()];
		}
		Line->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(EndWidth)
			.HAlign(HAlign_Right)
			[
				End
			]
		];
		return Line;
	}

	/** Adds the limit at the size on screen, or takes it away. */
	void AddLimitEntry(FMenuBuilder& Menu, const TSharedRef<FPrismSizeLimits>& Limits, EPrismSizeLimit Limit, FName Icon, const FText& Add, const FText& Remove)
	{
		const bool bOn = Limits->IsOnAnywhere(Limit);
		Menu.AddMenuEntry(bOn ? Remove : Add, FText::GetEmpty(), PrismEditorStyle::GetIcon(Icon), FUIAction(FExecuteAction::CreateLambda([Limits, Limit, bOn]()
		{
			if (bOn)
			{
				Limits->Clear({ Limit });
			}
			else
			{
				Limits->SetToShown(Limit);
			}
		})));
	}

	TSharedRef<SWidget> MakeMenu(const TSharedRef<FPrismSizeLimits>& Limits, const FAxis& Axis)
	{
		const bool bWidth = Axis.Fixed == EPrismSizeLimit::Width;
		FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
		Menu.AddMenuEntry(bWidth ? LOCTEXT("FixedWidth", "Fixed width") : LOCTEXT("FixedHeight", "Fixed height"),
			LOCTEXT("FixedTip", "A size of its own, whatever is inside"), PrismEditorStyle::GetIcon(PrismEditorStyle::SizeFixed[Axis.Icon]),
			FUIAction(FExecuteAction::CreateLambda([Limits, Limit = Axis.Fixed]()
			{
				// A number that is there already is a choice, not something to measure again.
				if (!Limits->IsOn(Limit).Get(false))
				{
					Limits->SetToShown(Limit);
				}
			}), FCanExecuteAction(), FIsActionChecked::CreateLambda([Limits, Limit = Axis.Fixed]() { return Limits->IsOn(Limit).Get(false); })),
			NAME_None, EUserInterfaceActionType::RadioButton);
		Menu.AddMenuEntry(LOCTEXT("Auto", "Auto"),
			LOCTEXT("AutoTip", "As large as what is inside, or as the slot makes it"), PrismEditorStyle::GetIcon(PrismEditorStyle::SizeAuto[Axis.Icon]),
			FUIAction(FExecuteAction::CreateLambda([Limits, Limit = Axis.Fixed]() { Limits->Clear({ Limit }); }),
				FCanExecuteAction(), FIsActionChecked::CreateLambda([Limits, Limit = Axis.Fixed]() { return !Limits->IsOnAnywhere(Limit); })),
			NAME_None, EUserInterfaceActionType::RadioButton);
		Menu.AddMenuSeparator();
		AddLimitEntry(Menu, Limits, Axis.Min, PrismEditorStyle::SizeMin[Axis.Icon],
			bWidth ? LOCTEXT("AddMinWidth", "Add min width") : LOCTEXT("AddMinHeight", "Add min height"),
			bWidth ? LOCTEXT("RemoveMinWidth", "Remove min width") : LOCTEXT("RemoveMinHeight", "Remove min height"));
		AddLimitEntry(Menu, Limits, Axis.Max, PrismEditorStyle::SizeMax[Axis.Icon],
			bWidth ? LOCTEXT("AddMaxWidth", "Add max width") : LOCTEXT("AddMaxHeight", "Add max height"),
			bWidth ? LOCTEXT("RemoveMaxWidth", "Remove max width") : LOCTEXT("RemoveMaxHeight", "Remove max height"));
		return Menu.MakeWidget();
	}

	TSharedRef<SWidget> MakeArrow(const TSharedRef<FPrismSizeLimits>& Limits, const FAxis& Axis)
	{
		return SNew(SComboButton)
			.ButtonStyle(FAppStyle::Get(), "SimpleButton")
			.ContentPadding(FMargin(2.f))
			.HasDownArrow(false)
			.ToolTipText(LOCTEXT("ArrowTip", "Fixed or automatic, and the min and max"))
			.OnGetMenuContent_Lambda([Limits, &Axis]() { return MakeMenu(Limits, Axis); })
			.ButtonContent()
			[
				SNew(SImage)
				.Image(FAppStyle::GetBrush("Icons.ChevronDown"))
				.DesiredSizeOverride(FVector2D(ArrowSize))
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			];
	}

	FText GetWidthLetter() { return LOCTEXT("W", "W"); }
	FText GetHeightLetter() { return LOCTEXT("H", "H"); }
}

TSharedRef<SWidget> PrismSizeRow::MakeHeader(const TSharedRef<FPrismSizeLimits>& Limits)
{
	using namespace PrismSizeRowPrivate;
	const FText Auto = LOCTEXT("Auto", "Auto");
	return MakeLine(Limits,
		MakeBox(Limits, EPrismSizeLimit::Width, MakeLetter(GetWidthLetter()), Auto, LOCTEXT("WidthTip", "Width. Type a number to fix it."), MakeArrow(Limits, Axes[0]), 0.f),
		MakeBox(Limits, EPrismSizeLimit::Height, MakeLetter(GetHeightLetter()), Auto, LOCTEXT("HeightTip", "Height. Type a number to fix it."), MakeArrow(Limits, Axes[1]), 0.f),
		PrismRowParts::MakeIconButton(PrismEditorStyle::GetBrush(PrismEditorStyle::Ratio), LOCTEXT("RatioTip", "Lock the aspect ratio: one side is fixed and the other follows it"),
			[Limits]() { Limits->ToggleRatio(); },
			[Limits]() { return Limits->IsOnAnywhere(EPrismSizeLimit::Ratio); }));
}

TSharedRef<SWidget> PrismSizeRow::MakePair(const TSharedRef<FPrismSizeLimits>& Limits, EPrismSizeLimit Width, EPrismSizeLimit Height)
{
	using namespace PrismSizeRowPrivate;
	const FText Off = LOCTEXT("Off", "\u2013");
	const FText Tooltip = LOCTEXT("LimitTip", "Type a number to set this limit. The arrow in the box above takes it away.");
	return MakeLine(Limits,
		DimUnused(Limits, Width, MakeBox(Limits, Width, MakeLetter(GetWidthLetter()), Off, Tooltip, nullptr, 0.f)),
		DimUnused(Limits, Height, MakeBox(Limits, Height, MakeLetter(GetHeightLetter()), Off, Tooltip, nullptr, 0.f)),
		PrismRowParts::MakeDeleteButton(LOCTEXT("RemoveTip", "Remove both"),
			[Limits, Width, Height]() { Limits->Clear({ Width, Height }); }));
}

TSharedRef<SWidget> PrismSizeRow::MakeRatio(const TSharedRef<FPrismSizeLimits>& Limits)
{
	using namespace PrismSizeRowPrivate;
	return MakeLine(Limits,
		MakeBox(Limits, EPrismSizeLimit::Ratio, nullptr, FText::GetEmpty(), LOCTEXT("RatioNumberTip", "Width divided by height: 1.78 is 16:9. Sums work: 16/9."), nullptr, MinRatio),
		nullptr, SNullWidget::NullWidget);
}

#undef LOCTEXT_NAMESPACE
