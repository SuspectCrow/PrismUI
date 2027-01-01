// A Prism Carousel beside a menu in a running game with a window: used with the keyboard, a gamepad's keys and the mouse.

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Containers/Ticker.h"
#include "Misc/AutomationTest.h"
#include "Slate/SPrismCarousel.h"
#include "Slate/SPrismCarouselPages.h"
#include "Slate/SPrismCarouselParts.h"
#include "Tests/PrismCarouselTestTypes.h"
#include "Tests/PrismScreenGame.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismCarousel.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismCarouselScreenTestsPrivate
{
	using PrismTests::FScreenGame;

	constexpr int32 MaxFramesToWait = 200;
	constexpr float FrameSeconds = 0.01f;
	constexpr float Seconds = 5.f;

	/** CommonUI decides which screen is in front in its own ticker, which a test does not reach. */
	void UpdateScreens()
	{
		FTSTicker::GetCoreTicker().Tick(FrameSeconds);
	}

	/**
	 * A menu of two buttons, and beside it a carousel. Its pages: one button; two buttons side by side; only text; one button.
	 */
	struct FScreen
	{
		explicit FScreen(FScreenGame& InGame)
			: Game(InGame)
			, Widget(CreateWidget<UPrismCarouselTestScreen>(InGame.Controller, UPrismCarouselTestScreen::StaticClass()))
		{
			UWidgetTree& Tree = *Widget->WidgetTree;
			UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
			Tree.RootWidget = Row;
			UVerticalBox* Menu = Tree.ConstructWidget<UVerticalBox>();
			Row->AddChildToHorizontalBox(Menu);
			for (UPrismButton*& Button : MenuButtons)
			{
				Button = Tree.ConstructWidget<UPrismButton>();
				Menu->AddChildToVerticalBox(Button);
			}
			Carousel = Tree.ConstructWidget<UPrismCarousel>();
			Row->AddChildToHorizontalBox(Carousel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			for (const int32 NumButtons : { 1, 2, 0, 1 })
			{
				UHorizontalBox* Page = Tree.ConstructWidget<UHorizontalBox>();
				Page->AddChildToHorizontalBox(Tree.ConstructWidget<UTextBlock>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				TArray<UPrismButton*>& Buttons = PageButtons.AddDefaulted_GetRef();
				for (int32 Index = 0; Index < NumButtons; ++Index)
				{
					Buttons.Add(Tree.ConstructWidget<UPrismButton>());
					Page->AddChildToHorizontalBox(Buttons.Last());
				}
				Carousel->AddChild(Page);
			}
			Widget->AddToViewport();
			Widget->ActivateWidget();
			for (int32 Frame = 0; Frame < MaxFramesToWait && Carousel->GetCachedGeometry().GetLocalSize().IsNearlyZero(); ++Frame)
			{
				Game.Tick();
			}
			// Away from the carousel: a pointer over it makes the time wait.
			Game.PointAt(GetCenter(MenuButtons[1]->GetCachedGeometry()));
		}

		~FScreen() { Widget->RemoveFromParent(); }

		static FVector2D GetCenter(const FGeometry& Geometry)
		{
			return FVector2D(Geometry.GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
		}

		const SPrismCarousel& GetSlate() const { return *Carousel->GetSlateCarousel(); }

		void FocusMenu() const
		{
			MenuButtons[0]->SetFocus();
			Game.Tick(2);
		}

		/** Lets the pages arrive. */
		void Settle() const
		{
			for (int32 Frame = 0; Frame < MaxFramesToWait && GetSlate().GetPages()->IsMoving(); ++Frame)
			{
				FPlatformProcess::Sleep(FrameSeconds);
				Game.Tick();
			}
			Game.Tick(2);
		}

		/** Where the focus is, for a test to compare: "menu", "1.0" for the first button of the second page, "carousel" or "elsewhere". */
		FString GetFocus() const
		{
			const TSharedPtr<SWidget> Focused = Game.GetFocused();
			const auto Has = [&Focused](const UWidget* Each)
			{
				const TSharedPtr<SWidget> Slate = Each->GetCachedWidget();
				return Slate.IsValid() && Focused.IsValid() && (Slate == Focused || Slate->HasFocusedDescendants());
			};
			if (Has(MenuButtons[0]) || Has(MenuButtons[1]))
			{
				return TEXT("menu");
			}
			for (int32 Page = 0; Page < PageButtons.Num(); ++Page)
			{
				for (int32 Index = 0; Index < PageButtons[Page].Num(); ++Index)
				{
					if (Has(PageButtons[Page][Index]))
					{
						return FString::Printf(TEXT("%d.%d"), Page, Index);
					}
				}
			}
			return Focused.Get() == &GetSlate() ? TEXT("carousel") : TEXT("elsewhere");
		}

		FScreenGame& Game;
		TStrongObjectPtr<UPrismCarouselTestScreen> Widget;
		UPrismButton* MenuButtons[2] = {};
		UPrismCarousel* Carousel = nullptr;
		TArray<TArray<UPrismButton*>> PageButtons;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselKeysTest, "PrismUI.Carousel.KeysOnScreen", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismCarouselKeysTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselScreenTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	const auto Walk = [this, &Game, &Screen](const FString& Device, const FKey& PressedKey, const TArray<FString>& Stops)
	{
		for (int32 Step = 0; Step < Stops.Num(); ++Step)
		{
			Game.Press(PressedKey);
			Screen.Settle();
			TestEqual(*FString::Printf(TEXT("%s, step %d"), *Device, Step + 1), Screen.GetFocus(), Stops[Step]);
		}
	};

	const TArray<FString> Forward = { TEXT("0.0"), TEXT("1.0"), TEXT("1.1"), TEXT("carousel"), TEXT("3.0"), TEXT("3.0") };
	const TArray<FString> Back = { TEXT("carousel"), TEXT("1.1"), TEXT("1.0"), TEXT("0.0"), TEXT("menu") };
	for (const bool bPeek : { false, true })
	{
		// The pages beside the active one must not catch the focus.
		Screen.Carousel->SetPeek(bPeek ? 80.f : 0.f);
		Screen.FocusMenu();
		const TCHAR* Kind = bPeek ? TEXT(" with a peek") : TEXT("");
		Walk(FString::Printf(TEXT("Right on the keyboard%s"), Kind), EKeys::Right, Forward);
		TestEqual(TEXT("The last page is in front"), Screen.Carousel->GetActivePage(), 3);
		Walk(FString::Printf(TEXT("Left on the keyboard%s"), Kind), EKeys::Left, Back);
		Walk(FString::Printf(TEXT("Right on the gamepad%s"), Kind), EKeys::Gamepad_DPad_Right, Forward);
		Walk(FString::Printf(TEXT("Left on the gamepad%s"), Kind), EKeys::Gamepad_DPad_Left, Back);
	}

	// Quick presses, with no time for the pages to arrive. From here each page has one stop only.
	Screen.PageButtons[1][1]->SetIsEnabled(false);
	Screen.FocusMenu();
	for (int32 Step = 0; Step < 4; ++Step)
	{
		Game.Press(EKeys::Right);
	}
	TestTrue(TEXT("The pages are still on their way"), Screen.GetSlate().GetPages()->IsMoving());
	TestEqual(TEXT("Four quick presses are four steps"), Screen.Carousel->GetActivePage(), 3);
	TestEqual(TEXT("... and the focus is on the last page already"), Screen.GetFocus(), FString(TEXT("3.0")));
	for (int32 Step = 0; Step < 3; ++Step)
	{
		Game.Press(EKeys::Left);
	}
	TestEqual(TEXT("Three quick presses back are three steps"), Screen.GetFocus(), FString(TEXT("0.0")));
	Screen.Settle();

	Screen.Carousel->SetWrap(true);
	Game.Press(EKeys::Left);
	Screen.Settle();
	TestEqual(TEXT("With Wrap, left on the first page goes to the last"), Screen.GetFocus(), FString(TEXT("3.0")));
	Game.Press(EKeys::Right);
	Screen.Settle();
	TestEqual(TEXT("... and right on the last to the first"), Screen.GetFocus(), FString(TEXT("0.0")));

	Screen.Carousel->NextPage();
	TestEqual(TEXT("A page turned by the game takes the focus along"), Screen.GetFocus(), FString(TEXT("1.0")));
	Screen.Carousel->RemoveChildAt(1);
	TestEqual(TEXT("A page that goes leaves its focus to the one that comes"), Screen.GetFocus(), FString(TEXT("carousel")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselMouseTest, "PrismUI.Carousel.MouseOnScreen", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismCarouselMouseTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselScreenTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	UPrismCarousel& Carousel = *Screen.Carousel;
	Carousel.SetPeek(80.f);
	Game.Tick(2);
	const auto ClickArrow = [&Game, &Screen](bool bNext)
	{
		Game.Click(FScreen::GetCenter(Screen.GetSlate().GetArrow(bNext)->GetCachedGeometry()), EKeys::LeftMouseButton);
	};

	TestFalse(TEXT("Nothing is before the first page"), Screen.GetSlate().GetArrow(false)->IsEnabled());
	ClickArrow(false);
	TestEqual(TEXT("... so that arrow does nothing"), Carousel.GetActivePage(), 0);
	ClickArrow(true);
	ClickArrow(true);
	TestEqual(TEXT("Two quick clicks on the other one are two pages"), Carousel.GetActivePage(), 2);
	Screen.Settle();
	ClickArrow(false);
	Screen.Settle();
	TestEqual(TEXT("The arrows go back too"), Carousel.GetActivePage(), 1);

	int32 Clicks = 0;
	Screen.PageButtons[1][1]->OnClicked().AddLambda([&Clicks]() { ++Clicks; });
	Game.Click(FScreen::GetCenter(Screen.PageButtons[1][1]->GetCachedGeometry()), EKeys::LeftMouseButton);
	TestEqual(TEXT("A button on the page is clicked"), Clicks, 1);

	const FGeometry Pages = Screen.GetSlate().GetPages()->GetCachedGeometry();
	const FVector2f Size = Pages.GetLocalSize();
	Game.Click(FVector2D(Pages.LocalToAbsolute(FVector2f(Size.X - 20.f, Size.Y * 0.8f))), EKeys::LeftMouseButton);
	Screen.Settle();
	TestEqual(TEXT("A page that peeks comes to the front when it is clicked"), Carousel.GetActivePage(), 2);

	const TSharedPtr<SPrismCarouselDots>& Dots = Screen.GetSlate().GetDots();
	for (const int32 Page : { 3, 0, 2 })
	{
		const FGeometry Row = Dots->GetCachedGeometry();
		Game.Click(FVector2D(Row.LocalToAbsolute(Dots->GetDotCenter(Page, Row.GetLocalSize()))), EKeys::LeftMouseButton);
		Screen.Settle();
		TestEqual(*FString::Printf(TEXT("Dot %d shows its page"), Page), Carousel.GetActivePage(), Page);
	}

	Carousel.SetShowArrows(false);
	Carousel.SetShowDots(false);
	Game.Tick(2);
	TestFalse(TEXT("The arrows can be left out"), Screen.GetSlate().GetArrow(true)->GetVisibility().IsVisible());
	TestFalse(TEXT("... and the dots"), Dots->GetVisibility().IsVisible());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselWaitingTest, "PrismUI.Carousel.WaitingOnScreen", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismCarouselWaitingTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselScreenTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	UPrismCarousel& Carousel = *Screen.Carousel;
	Carousel.SetAutoAdvance(Seconds);
	Screen.FocusMenu();
	const auto PassTime = [&Carousel]()
	{
		UpdateScreens();
		const int32 Before = Carousel.GetActivePage();
		Carousel.GetSlateCarousel()->AdvanceTime(Seconds);
		return Carousel.GetActivePage() != Before;
	};
	const FVector2D Away = FScreen::GetCenter(Screen.MenuButtons[1]->GetCachedGeometry());

	TestTrue(TEXT("With the focus on the menu the next page comes"), PassTime());
	Screen.Settle();
	Game.PointAt(FScreen::GetCenter(Carousel.GetCachedGeometry()));
	TestFalse(TEXT("It waits while the pointer is over it"), PassTime());
	Game.PointAt(Away);
	TestTrue(TEXT("... and goes on when it leaves"), PassTime());
	Screen.Settle();

	Screen.Widget->DeactivateWidget();
	Game.Tick(2);
	TestFalse(TEXT("It waits while the screen is not in front"), PassTime());
	Screen.Widget->ActivateWidget();
	Game.Tick(2);
	TestTrue(TEXT("... and goes on when it is again"), PassTime());
	Screen.Settle();

	// Above the menu, a second screen: the first one is still there, but not in front.
	{
		FScreen Above(Game);
		Game.Tick(2);
		TestFalse(TEXT("It waits under another screen"), PassTime());
		Above.Widget->DeactivateWidget();
		Game.Tick(2);
	}
	Screen.FocusMenu();
	TestTrue(TEXT("... and goes on when that one closes"), PassTime());
	Screen.Settle();

	const int32 Before = Carousel.GetActivePage();
	Game.Press(EKeys::Right);
	TestFalse(TEXT("It waits while the focus is inside"), PassTime());
	TestTrue(TEXT("... without stopping: no page was turned"), Carousel.IsAutoAdvancing() && Carousel.GetActivePage() == Before);
	Carousel.NextPage();
	Carousel.PreviousPage();
	Screen.FocusMenu();
	TestFalse(TEXT("The player's turn stops it"), Carousel.IsAutoAdvancing());
	Screen.Widget->DeactivateWidget();
	Screen.Widget->ActivateWidget();
	TestTrue(TEXT("Opening the screen again starts it"), Carousel.IsAutoAdvancing());
	return true;
}

#endif
