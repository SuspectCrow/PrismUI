#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Slate/PrismTooltipArrow.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismTooltipStyle.h"
#include "Tests/PrismTextDrawTestCommon.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltip.h"
#include "Widgets/PrismTooltipPresenter.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTooltipPlacementTest, "PrismUI.Tooltip.Placement", PrismTests::Flags)
bool FPrismTooltipPlacementTest::RunTest(const FString& Parameters)
{
	const FVector2D Screen(1000.0, 600.0);
	const FVector2D Tooltip(200.0, 50.0);
	const float Offset = 8.f;
	EPrismTooltipPlacement Used;

	// A 100 x 40 widget in the middle of the screen: every side has room.
	const FBox2D Middle(FVector2D(450.0, 280.0), FVector2D(550.0, 320.0));
	TestTrue(TEXT("Top: above, centred"), UPrismTooltipPresenter::ComputeTooltipPosition(Middle, Tooltip, Screen, EPrismTooltipPlacement::Top, Offset, Used).Equals(FVector2D(400.0, 222.0), 0.01) && Used == EPrismTooltipPlacement::Top);
	TestTrue(TEXT("Bottom: below, centred"), UPrismTooltipPresenter::ComputeTooltipPosition(Middle, Tooltip, Screen, EPrismTooltipPlacement::Bottom, Offset, Used).Equals(FVector2D(400.0, 328.0), 0.01));
	TestTrue(TEXT("Left: to the left, centred"), UPrismTooltipPresenter::ComputeTooltipPosition(Middle, Tooltip, Screen, EPrismTooltipPlacement::Left, Offset, Used).Equals(FVector2D(242.0, 275.0), 0.01));
	TestTrue(TEXT("Right: to the right, centred"), UPrismTooltipPresenter::ComputeTooltipPosition(Middle, Tooltip, Screen, EPrismTooltipPlacement::Right, Offset, Used).Equals(FVector2D(558.0, 275.0), 0.01));

	// A widget at the top edge has no room above: the tooltip goes below.
	const FBox2D AtTop(FVector2D(450.0, 10.0), FVector2D(550.0, 50.0));
	FVector2D Position = UPrismTooltipPresenter::ComputeTooltipPosition(AtTop, Tooltip, Screen, EPrismTooltipPlacement::Top, Offset, Used);
	TestTrue(TEXT("No room above: flipped below"), Used == EPrismTooltipPlacement::Bottom && Position.Equals(FVector2D(400.0, 58.0), 0.01));

	// A widget in the top-left corner: the tooltip stays below it and slides right to stay on the screen.
	const FBox2D Corner(FVector2D(0.0, 0.0), FVector2D(40.0, 40.0));
	Position = UPrismTooltipPresenter::ComputeTooltipPosition(Corner, Tooltip, Screen, EPrismTooltipPlacement::Top, Offset, Used);
	TestTrue(TEXT("In a corner: flipped and moved inside the screen"), Used == EPrismTooltipPlacement::Bottom && Position.Equals(FVector2D(8.0, 48.0), 0.01));

	// At the right edge a Right tooltip flips to the left.
	const FBox2D AtRight(FVector2D(900.0, 280.0), FVector2D(990.0, 320.0));
	Position = UPrismTooltipPresenter::ComputeTooltipPosition(AtRight, Tooltip, Screen, EPrismTooltipPlacement::Right, Offset, Used);
	TestTrue(TEXT("No room on the right: flipped left"), Used == EPrismTooltipPlacement::Left && Position.Equals(FVector2D(692.0, 275.0), 0.01));

	// Alignment: along the side it is on, and still on the screen.
	const auto Aligned = [&](EPrismTooltipPlacement Placement, EPrismTooltipAlignment Alignment) { return UPrismTooltipPresenter::ComputeTooltipPosition(Middle, Tooltip, Screen, Placement, Offset, Used, Alignment); };
	TestTrue(TEXT("Start: the left edges line up"), Aligned(EPrismTooltipPlacement::Top, EPrismTooltipAlignment::Start).Equals(FVector2D(450.0, 222.0), 0.01));
	TestTrue(TEXT("End: the right edges line up"), Aligned(EPrismTooltipPlacement::Bottom, EPrismTooltipAlignment::End).Equals(FVector2D(350.0, 328.0), 0.01));
	TestTrue(TEXT("Start beside the widget: the top edges line up"), Aligned(EPrismTooltipPlacement::Right, EPrismTooltipAlignment::Start).Equals(FVector2D(558.0, 280.0), 0.01));
	TestEqual(TEXT("Start near the screen's end still stays inside"), UPrismTooltipPresenter::ComputeTooltipPosition(AtRight, Tooltip, Screen, EPrismTooltipPlacement::Top, Offset, Used, EPrismTooltipAlignment::Start).X, 792.0, 0.01);

	// Following the pointer: below and right of it, and on the other side near the screen's far edges.
	const FBox2D Cursor(FVector2D(500.0, 300.0), FVector2D(500.0, 300.0));
	TestTrue(TEXT("Cursor: below and right of the pointer"), UPrismTooltipPresenter::ComputeTooltipPosition(Cursor, Tooltip, Screen, EPrismTooltipPlacement::Cursor, Offset, Used).Equals(FVector2D(508.0, 308.0), 0.01));
	const FBox2D CursorFar(FVector2D(950.0, 580.0), FVector2D(950.0, 580.0));
	TestTrue(TEXT("Cursor near the far corner: above and left of the pointer"), UPrismTooltipPresenter::ComputeTooltipPosition(CursorFar, Tooltip, Screen, EPrismTooltipPlacement::Cursor, Offset, Used).Equals(FVector2D(742.0, 522.0), 0.01));

	// A tooltip larger than the screen starts at the margin instead of hanging off the top-left.
	Position = UPrismTooltipPresenter::ComputeTooltipPosition(Middle, FVector2D(2000.0, 50.0), Screen, EPrismTooltipPlacement::Top, Offset, Used);
	TestEqual(TEXT("Too wide: starts at the margin"), Position.X, 8.0, 0.01);

	// A row in a panel: level with the row, past the panel's edges.
	const FBox2D Row(FVector2D(110.0, 200.0), FVector2D(290.0, 236.0));
	const FBox2D Panel(FVector2D(100.0, 100.0), FVector2D(300.0, 400.0));
	TestTrue(TEXT("Beside: the panel's width, the row's height"), UPrismTooltipPresenter::ReachEdges(Row, Panel, EPrismTooltipPlacement::Right) == FBox2D(FVector2D(100.0, 200.0), FVector2D(300.0, 236.0)));
	TestTrue(TEXT("Above or below: the panel's height, the row's width"), UPrismTooltipPresenter::ReachEdges(Row, Panel, EPrismTooltipPlacement::Top) == FBox2D(FVector2D(110.0, 100.0), FVector2D(290.0, 400.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTooltipWidgetTest, "PrismUI.Widgets.Tooltip", PrismTests::Flags)
bool FPrismTooltipWidgetTest::RunTest(const FString& Parameters)
{
	UWorld* World = nullptr;
	if (GEngine)
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World())
			{
				World = Context.World();
				break;
			}
		}
	}
	if (!TestNotNull(TEXT("A world to create the tooltip in"), World))
	{
		return false;
	}

	UPrismTooltipWidget* Tooltip = CreateWidget<UPrismTooltipWidget>(World, UPrismTooltipWidget::StaticClass());
	if (!TestNotNull(TEXT("The tooltip is created without a Blueprint"), Tooltip))
	{
		return false;
	}
	{
		const TSharedRef<SWidget> Slate = Tooltip->TakeWidget();
		if (!TestTrue(TEXT("It built a title, a body and a hint"), Tooltip->GetTitleText() && Tooltip->GetBodyText() && Tooltip->GetHintText()))
		{
			return false;
		}

		FPrismTooltipContent Content;
		Content.Title = FText::FromString(TEXT("Sprint"));
		TestFalse(TEXT("Content with a title is not empty"), Content.IsEmpty());
		TestTrue(TEXT("Content without anything is empty"), FPrismTooltipContent().IsEmpty());

		Tooltip->SetContent(Content);
		TestEqual(TEXT("The title is shown"), Tooltip->GetTitleText()->GetText().ToString(), FString(TEXT("Sprint")));
		TestTrue(TEXT("Lines without text take no room"), Tooltip->GetBodyText()->GetVisibility() == ESlateVisibility::Collapsed && Tooltip->GetHintText()->GetVisibility() == ESlateVisibility::Collapsed);

		TestFalse(TEXT("The body wraps at its own width only, never at the room it was given"), Tooltip->GetBodyText()->GetAutoWrapText());

		Slate->SlatePrepass(1.f);
		const double TitleOnlyHeight = Slate->GetDesiredSize().Y;

		Content.Body = FText::FromString(TEXT("Hold to run faster. Uses stamina."));
		Content.Hint = FText::FromString(TEXT("Left Shift"));
		Tooltip->SetContent(Content);
		TestTrue(TEXT("Body and hint appear"), Tooltip->GetBodyText()->GetVisibility() != ESlateVisibility::Collapsed && Tooltip->GetHintText()->GetVisibility() != ESlateVisibility::Collapsed);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("...and the tooltip grows"), Slate->GetDesiredSize().Y > TitleOnlyHeight);
	}
	Tooltip->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTooltipArrowTest, "PrismUI.Tooltip.Arrow", PrismTests::Flags)
bool FPrismTooltipArrowTest::RunTest(const FString& Parameters)
{
	// A 200 x 50 panel with corners of 8: the arrow is 6 long and 12 wide.
	const FVector2f Panel(200.f, 50.f);
	const auto Tip = [&Panel](EPrismTooltipPlacement Placement, float Along) { return PrismTooltipArrow::Compute(Panel, 8.f, Placement, Along, 6.f, 12.f, 0.f).Tip; };
	TestTrue(TEXT("Above its widget: the arrow points down"), Tip(EPrismTooltipPlacement::Top, 100.f).Equals(FVector2f(100.f, 56.f), 0.01f));
	TestTrue(TEXT("Below: up"), Tip(EPrismTooltipPlacement::Bottom, 60.f).Equals(FVector2f(60.f, -6.f), 0.01f));
	TestTrue(TEXT("To the left: right"), Tip(EPrismTooltipPlacement::Left, 25.f).Equals(FVector2f(206.f, 25.f), 0.01f));
	TestTrue(TEXT("To the right: left"), Tip(EPrismTooltipPlacement::Right, 25.f).Equals(FVector2f(-6.f, 25.f), 0.01f));
	TestTrue(TEXT("It stays off the rounded corners"), Tip(EPrismTooltipPlacement::Top, 2.f).Equals(FVector2f(14.f, 56.f), 0.01f) && Tip(EPrismTooltipPlacement::Top, 500.f).Equals(FVector2f(186.f, 56.f), 0.01f));
	TestTrue(TEXT("A side too short for it: the middle"), PrismTooltipArrow::Compute(FVector2f(20.f, 20.f), 10.f, EPrismTooltipPlacement::Top, 2.f, 6.f, 12.f, 0.f).Tip.Equals(FVector2f(10.f, 26.f), 0.01f));
	return true;
}

namespace PrismTooltipTestsPrivate
{
	UPrismTooltipWidget* MakeTooltip()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World())
			{
				return CreateWidget<UPrismTooltipWidget>(Context.World(), UPrismTooltipWidget::StaticClass());
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTooltipStyleTest, "PrismUI.Tooltip.Style", PrismTests::Flags)
bool FPrismTooltipStyleTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UPrismTooltipWidget> Tooltip(PrismTooltipTestsPrivate::MakeTooltip());
	if (!TestNotNull(TEXT("The tooltip is created"), Tooltip.Get()))
	{
		return false;
	}
	const TStrongObjectPtr<UPrismTooltipStyle> Style(NewObject<UPrismTooltipStyle>(GetTransientPackage()));
	Style->Panel.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
	Style->TitleTypography = TEXT("Heading.Small");
	Style->BodyColor = FPrismColor(FLinearColor::Green);
	Style->Padding = FMargin(20.f);

	const TSharedRef<SWidget> Slate = Tooltip->TakeWidget();
	FPrismTooltipContent Content;
	Content.Title = FText::FromString(TEXT("Sprint"));
	Tooltip->SetContent(Content);
	const auto PanelColor = [&Tooltip]() { return Tooltip->GetPanel()->GetSlateShape()->GetShape().Fills[0].Color; };
	const FLinearColor BuiltIn = PanelColor();
	Slate->SlatePrepass(1.f);
	const FVector2D PlainSize = Slate->GetDesiredSize();

	Tooltip->SetStyle(Style.Get(), NAME_None);
	TestTrue(TEXT("The panel takes the style's fill"), PrismTests::NearlyEqual(PanelColor(), FLinearColor::Red));
	TestEqual(TEXT("...the title its text style"), Tooltip->GetTitleText()->GetTypography(), FName(TEXT("Heading.Small")));
	TestTrue(TEXT("...the body its colour"), PrismTests::NearlyEqual(Tooltip->GetBodyText()->GetColorAndOpacity().GetSpecifiedColor(), FLinearColor::Green));

	// The arrow needs room on the side that faces the widget, and none on a tooltip that follows the pointer.
	Tooltip->ReserveArrow(EPrismTooltipPlacement::Top);
	TestTrue(TEXT("No arrow, no room for one"), !Tooltip->HasArrow(EPrismTooltipPlacement::Top) && Tooltip->GetPadding() == FMargin(0.f));
	Style->bShowArrow = true;
	Style->ArrowLength = 7.f;
	Tooltip->ReserveArrow(EPrismTooltipPlacement::Top);
	TestTrue(TEXT("Above its widget: room at the bottom"), Tooltip->GetPadding() == FMargin(0.f, 0.f, 0.f, 7.f));
	Tooltip->ReserveArrow(EPrismTooltipPlacement::Right);
	TestTrue(TEXT("To the right: room at the left, and only there"), Tooltip->GetPadding() == FMargin(7.f, 0.f, 0.f, 0.f));
	Tooltip->ReserveArrow(EPrismTooltipPlacement::Cursor);
	TestTrue(TEXT("Following the pointer: none"), Tooltip->GetPadding() == FMargin(0.f));

	Tooltip->SetStyle(nullptr, NAME_None);
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("Without the style the built-in look is back"), PrismTests::NearlyEqual(PanelColor(), BuiltIn) && Slate->GetDesiredSize().Equals(PlainSize, 0.01));
	Tooltip->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTooltipArrowDrawTest, "PrismUI.Tooltip.ArrowDraw", PrismTextDrawTests::DrawFlags)
bool FPrismTooltipArrowDrawTest::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UPrismTooltipWidget> Tooltip(PrismTooltipTestsPrivate::MakeTooltip());
	if (!TestNotNull(TEXT("The tooltip is created"), Tooltip.Get()))
	{
		return false;
	}
	// A red panel with a green border and no shadow, above its widget; the arrow leaves it at 40.
	const TStrongObjectPtr<UPrismTooltipStyle> Style(NewObject<UPrismTooltipStyle>(GetTransientPackage()));
	Style->Panel = FPrismShapeAppearance::MakeSolid(FPrismColor(FLinearColor::Red), FPrismCornerRadius(4.f));
	Style->Panel.Strokes.Emplace(FPrismColor(FLinearColor::Green), 2.f, EPrismStrokeAlignment::Inside);
	Style->bShowArrow = true;
	Style->ArrowLength = 12.f;
	Style->ArrowWidth = 24.f;
	const TSharedRef<SWidget> Slate = Tooltip->TakeWidget();
	FPrismTooltipContent Content;
	Content.Title = FText::FromString(TEXT("A tooltip wide enough"));
	Tooltip->SetStyle(Style.Get(), NAME_None);
	Tooltip->SetContent(Content);
	Tooltip->ReserveArrow(EPrismTooltipPlacement::Top);
	Tooltip->PointArrow(EPrismTooltipPlacement::Top, 40.f);

	FIntPoint Size;
	TArray<FLinearColor> Pixels;
	if (!TestTrue(TEXT("The tooltip draws"), PrismTextDrawTests::Draw(Slate, 1.f, Size, Pixels)))
	{
		return false;
	}
	const int32 PanelBottom = Size.Y - 12;
	const auto At = [&Pixels, &Size](int32 X, int32 Y) { return Pixels[Y * Size.X + X]; };
	const auto Describe = [&At](int32 X, int32 Y) { return At(X, Y).ToString(); };
	TestTrue(TEXT("The arrow is the panel's red: ") + Describe(40, PanelBottom + 3), At(40, PanelBottom + 3).R > 0.9f && At(40, PanelBottom + 3).G < 0.1f);
	TestTrue(TEXT("...with no border across its foot: ") + Describe(40, PanelBottom - 1), At(40, PanelBottom - 1).R > 0.9f && At(40, PanelBottom - 1).G < 0.1f);
	TestTrue(TEXT("The border goes on beside it: ") + Describe(70, PanelBottom - 1), At(70, PanelBottom - 1).G > 0.9f);
	TestTrue(TEXT("...and along the arrow's sides"), [&]() { for (int32 X = 28; X < 40; ++X) { if (At(X, PanelBottom + 5).G > 0.7f) { return true; } } return false; }());
	TestTrue(TEXT("Next to the arrow nothing is drawn: ") + Describe(80, PanelBottom + 4), At(80, PanelBottom + 4).A < 0.01f);
	Tooltip->ReleaseSlateResources(true);
	return true;
}

#endif
