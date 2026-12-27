#include "Fill/SPrismSolidPage.h"

#include "DetailLayoutBuilder.h"
#include "Fill/PrismFillEdit.h"
#include "Fill/PrismFillRows.h"
#include "Fill/SPrismColorPad.h"
#include "Fill/SPrismEyeDropper.h"
#include "Layout/PrismNumberBox.h"
#include "PrismEditorStyle.h"
#include "PropertyHandle.h"
#include "Tokens/PrismColorValue.h"
#include "Tokens/PrismDragEdit.h"
#include "Tokens/PrismTokenField.h"
#include "Tokens/PrismTokenKind.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismSolidPagePrivate
{
	constexpr float AreaHeight = 180.f;
	constexpr float SwatchGap = 6.f;
	/** For the half of the handle that is above the area at the brightest colours. */
	constexpr float HandleRoom = 8.f;
	/** Eight of them and their gaps are as wide as the window opens. */
	const FVector2D SwatchSize(43.0, 24.0);
	constexpr float SwatchFrame = 2.f;
}

void SPrismSolidPage::Construct(const FArguments&, const TSharedRef<FPrismFillEdit>& InFill)
{
	using namespace PrismSolidPagePrivate;
	using namespace PrismFillRows;
	Fill = InFill;
	Opacity = MakeShared<FPrismDragEdit>(Fill->GetColorOpacity());

	// A press can outlive the page (an undo makes a new one): what ends it holds the fill, not the page.
	FPrismPadArgs Area;
	Area.Begin = [InFill]() { InFill->BeginColor(); };
	Area.End = [InFill]() { InFill->EndColor(); };
	Area.Get = [this]() { return Fill->GetColor().IsSet() ? FVector2f(GetHsv().Saturation, 1.f - GetHsv().Value) : TOptional<FVector2f>(); };
	Area.Set = [this](const FVector2f& Place) { Pick({ GetHsv().Hue, Place.X, 1.f - Place.Y }); };

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		.Padding(Margin, HandleRoom, Margin, Gap)
		[
			SNew(SBox)
			.HeightOverride(AreaHeight)
			[
				SNew(SPrismColorArea, [this]() -> const FPrismHsv& { return GetHsv(); }, MoveTemp(Area))
				.ToolTipText(LOCTEXT("AreaTip", "Drag to pick a colour: more colour to the right, darker below. It takes the place of a token."))
			]
		]
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			MakeBars()
		]
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(0.f, 0.f, Gap, 0.f)
			[
				SNew(STextBlock).Font(IDetailLayoutBuilder::GetDetailFont()).ColorAndOpacity(FSlateColor::UseSubduedForeground()).Text(LOCTEXT("Hex", "Hex"))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				MakeHexBox(InFill)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(SwatchGap, 0.f, 0.f, 0.f)
			[
				PrismColorValue::MakePercentBox(Fill->GetColorOpacity())
			]
		]
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f, Margin, SwatchGap)
		[
			SNew(STextBlock)
			.Font(IDetailLayoutBuilder::GetDetailFontBold())
			.Text(LOCTEXT("ThemeColors", "Theme Colors"))
			.ToolTipText(LOCTEXT("ThemeColorsTip", "Click one to bind the fill to that token: it then changes with the theme. The Tokens page has the same colours with their names."))
		]
		+ SScrollBox::Slot()
		.Padding(Margin, 0.f, Margin, Gap)
		[
			SAssignNew(Swatches, SWrapBox)
			.UseAllottedSize(true)
			.InnerSlotPadding(FVector2D(SwatchGap, SwatchGap))
		]
	];
	Refresh();
}

const FPrismHsv& SPrismSolidPage::GetHsv()
{
	if (const TOptional<FLinearColor> Color = Fill->GetColor())
	{
		Hsv.Follow(*Color);
	}
	return Hsv;
}

void SPrismSolidPage::Pick(const FPrismHsv& Picked)
{
	Hsv = Picked;
	// Its own alpha stays: the opacity has a bar of its own.
	Fill->SetColor(Hsv.ToColor().CopyWithNewOpacity(Fill->GetColor().Get(FLinearColor::White).A));
}

TSharedRef<SWidget> SPrismSolidPage::MakeBars()
{
	using namespace PrismFillRows;
	FPrismPadArgs Hue;
	Hue.Begin = [Fill = Fill]() { Fill->BeginColor(); };
	Hue.End = [Fill = Fill]() { Fill->EndColor(); };
	Hue.Get = [this]() { return Fill->GetColor().IsSet() ? FVector2f(GetHsv().Hue, 0.5f) : TOptional<FVector2f>(); };
	Hue.Set = [this](const FVector2f& Place) { Pick({ Place.X, GetHsv().Saturation, GetHsv().Value }); };

	FPrismPadArgs Alpha;
	Alpha.Begin = [Opacity = Opacity]() { Opacity->Begin(); };
	Alpha.End = [Opacity = Opacity]() { Opacity->End(); };
	Alpha.Get = [this]()
	{
		const TOptional<float> Share = PrismNumberBox::Read(*Fill->GetColorOpacity());
		return Share.IsSet() ? FVector2f(FMath::Clamp(*Share, 0.f, 1.f), 0.5f) : TOptional<FVector2f>();
	};
	Alpha.Set = [this](const FVector2f& Place) { Opacity->Set(LexToString(FMath::GridSnap(Place.X, 0.01f))); };

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(0.f, 0.f, Gap, 0.f)
		[
			SNew(SPrismEyeDropper, [Fill = Fill](const FLinearColor& Color)
			{
				Fill->SetColor(Color.CopyWithNewOpacity(Fill->GetColor().Get(FLinearColor::White).A));
			})
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(SPrismColorTrack, [](float Share) { return FPrismHsv{ Share, 1.f, 1.f }.ToColor(); }, MoveTemp(Hue))
				.ToolTipText(LOCTEXT("HueTip", "The hue"))
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SPrismColorTrack, [this](float Share) { return Fill->GetColor().Get(FLinearColor::White).CopyWithNewOpacity(Share); }, MoveTemp(Alpha))
				.bChecker(true)
				.ToolTipText(LOCTEXT("AlphaTip", "The opacity. A token keeps its colour and takes this on top."))
			]
		];
}

void SPrismSolidPage::Refresh()
{
	const TSharedRef<FPrismTokenField> Field = Fill->GetColorField();
	TArray<FThemeColor> Now;
	for (const FName Token : Field->GetKind().GetTokens())
	{
		const FPrismTokenPreview Preview = Token.IsNone() ? FPrismTokenPreview() : PrismTokens::Describe(Field->GetKind(), Field->GetTheme(), Token);
		if (Preview.bFound && Preview.Color.IsSet())
		{
			Now.Add({ Token, *Preview.Color });
		}
	}
	if (Now == ThemeColors)
	{
		return;
	}
	ThemeColors = MoveTemp(Now);
	Swatches->ClearChildren();
	for (const FThemeColor& Entry : ThemeColors)
	{
		Swatches->AddSlot()[MakeThemeColor(Entry)];
	}
}

TSharedRef<SWidget> SPrismSolidPage::MakeThemeColor(const FThemeColor& Entry)
{
	using namespace PrismSolidPagePrivate;
	return SNew(SBox)
		.WidthOverride(SwatchSize.X)
		.HeightOverride(SwatchSize.Y)
		[
			SNew(SBorder)
			.BorderImage(PrismEditorStyle::GetBrush(PrismEditorStyle::RoundBox))
			.BorderBackgroundColor_Lambda([this, Token = Entry.Token]()
			{
				return Fill->GetColorField()->GetToken() == Token ? PrismEditorStyle::Purple : FLinearColor::Transparent;
			})
			.Padding(SwatchFrame)
			.Cursor(EMouseCursor::Hand)
			.ToolTipText(FText::Format(LOCTEXT("ThemeColorTip", "{0}: {1}. Click to bind the fill to it."), FText::FromName(Entry.Token), FText::FromString(PrismTokens::ToHex(Entry.Color))))
			.OnMouseButtonDown_Lambda([this, Token = Entry.Token](const FGeometry&, const FPointerEvent& Event)
			{
				if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
				{
					return FReply::Unhandled();
				}
				if (Fill->GetColorField()->CanEdit())
				{
					Fill->GetColorField()->SetToken(Token);
				}
				return FReply::Handled();
			})
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SColorBlock)
					.Color(Entry.Color)
					.ShowBackgroundForAlpha(true)
					.CornerRadius(FVector4(SwatchFrame, SwatchFrame, SwatchFrame, SwatchFrame))
					.Size(SwatchSize)
				]
				+ SOverlay::Slot()
				[
					SNew(SImage)
					.Image(PrismEditorStyle::GetBrush(PrismEditorStyle::SwatchOutline))
					.Visibility(EVisibility::HitTestInvisible)
				]
			]
		];
}

#undef LOCTEXT_NAMESPACE
