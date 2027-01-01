#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Components/WidgetSwitcher.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Input/HittestGrid.h"
#include "PrismShowcase.h"
#include "PrismShowcaseListsPage.h"
#include "PrismShowcasePage.h"
#include "PrismShowcaseSamplePage.h"
#include "PrismShowcaseScreen.h"
#include "Types/NavigationMetaData.h"
#include "Types/ReflectionMetadata.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/PrismActionBar.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismLoadingFill.h"
#include "Widgets/PrismReveal.h"
#include "Widgets/PrismScreenStack.h"
#include "Widgets/PrismSectionParts.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismStepperParts.h"
#include "Widgets/PrismTabBar.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTileView.h"
#include "Widgets/SVirtualWindow.h"

namespace PrismShowcaseTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const TCHAR* const ShowcasePath = TEXT("/PrismUI/Showcase/WBP_PrismShowcase.WBP_PrismShowcase_C");

	/** A running game with one player and no window, and the showcase open in it. */
	struct FGame
	{
		FGame()
		{
			GameInstance.Reset(NewObject<UGameInstance>(GEngine));
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			UGameViewportClient* Viewport = NewObject<UGameViewportClient>(GEngine);
			GameInstance->GetWorldContext()->GameViewport = Viewport;
			Viewport->Init(*GameInstance->GetWorldContext(), GameInstance.Get(), /*bCreateNewAudioDevice*/ false);
			ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine);
			GameInstance->AddLocalPlayer(Player, FPlatformUserId::CreateFromInternalId(0));
			APlayerController* Controller = World->SpawnActor<APlayerController>();
			World->AddController(Controller);
			Controller->SetPlayer(Player);
			if (UClass* Class = LoadClass<UPrismShowcase>(nullptr, ShowcasePath))
			{
				Showcase.Reset(CreateWidget<UPrismShowcase>(Controller, Class));
			}
		}

		~FGame()
		{
			Showcase.Reset();
			GameInstance->Shutdown();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		template <typename WidgetType>
		WidgetType* Find(const TCHAR* Name) const { return Showcase->WidgetTree->FindWidget<WidgetType>(Name); }

		/** Opens the page of that class. */
		template <typename PageType>
		PageType* Open() const
		{
			const int32 Index = Showcase->Pages.IndexOfByPredicate([](const FPrismShowcasePageEntry& Page)
			{
				const UClass* Class = Page.Widget.LoadSynchronous();
				return Class && Class->IsChildOf<PageType>();
			});
			Showcase->ShowPage(Index);
			return Cast<PageType>(Showcase->GetPage());
		}

		TStrongObjectPtr<UGameInstance> GameInstance;
		TStrongObjectPtr<UPrismShowcase> Showcase;
		UWorld* World = nullptr;
	};

	/** Lays out and paints a window, which also fills the grid Slate looks for the next widget in. */
	void Paint(const TSharedRef<SVirtualWindow>& Window, FHittestGrid& Grid, const FVector2D& Size)
	{
		Window->SlatePrepass(1.0f);
		Grid.SetHittestArea(FVector2D::ZeroVector, Size);
		Grid.Clear();
		FSlateWindowElementList Elements(Window);
		const FPaintArgs Args(nullptr, Grid, FVector2D::ZeroVector, FSlateApplication::Get().GetCurrentTime(), 0.05f);
		Window->Paint(Args, FGeometry::MakeRoot(Size, FSlateLayoutTransform()), FSlateRect(FVector2D::ZeroVector, Size), Elements, 0, FWidgetStyle(), true);
	}

	/**
	 * Where an arrow key goes from a widget, or null. What the widget itself answers comes first (a slider keeps left and right), then
	 * the rules of what it is in. A list's own answer is left out: it moves its selection, and the grid finds the same row.
	 */
	TSharedPtr<SWidget> Navigate(FHittestGrid& Grid, const TSharedRef<SVirtualWindow>& Window, const TSharedRef<SWidget>& From, EUINavigation Direction)
	{
		const auto FindIn = [&](const TSharedRef<SWidget>& Bounds, const FNavigationReply& Reply)
		{
			return Grid.FindNextFocusableWidget(FArrangedWidget(From, From->GetPaintSpaceGeometry()), Direction, Reply,
				FArrangedWidget(Bounds, Bounds->GetPaintSpaceGeometry()), 0);
		};
		const FNavigationReply Own = From->OnNavigation(From->GetPaintSpaceGeometry(), FNavigationEvent(FModifierKeysState(), 0, Direction, ENavigationGenesis::Keyboard));
		if (Own.GetBoundaryRule() == EUINavigationRule::Stop)
		{
			return nullptr;
		}
		for (TSharedPtr<SWidget> Each = From; Each; Each = Each->GetParentWidget())
		{
			const TSharedPtr<FNavigationMetaData> Rules = Each->GetMetaData<FNavigationMetaData>();
			const EUINavigationRule Rule = Rules ? Rules->GetBoundaryRule(Direction) : EUINavigationRule::Escape;
			if (Rule == EUINavigationRule::Escape)
			{
				continue;
			}
			if (Rule == EUINavigationRule::Explicit)
			{
				return Rules->GetFocusRecipient(Direction).Pin();
			}
			const FNavigationDelegate& Delegate = Rules->GetFocusDelegate(Direction);
			const TSharedPtr<SWidget> Inside = Rule == EUINavigationRule::Custom ? nullptr : FindIn(Each.ToSharedRef(), FNavigationReply::Stop());
			return !Inside && Delegate.IsBound() ? Delegate.Execute(Direction) : Inside;
		}
		return FindIn(Window, FNavigationReply::Escape());
	}

	/** Who has the focus once a widget got it: a text input and a button hand it to a part of theirs. */
	TSharedRef<SWidget> Focus(TSharedRef<SWidget> Widget)
	{
		for (int32 Step = 0; Step < 4; ++Step)
		{
			const TSharedPtr<SWidget> Next = Widget->OnFocusReceived(Widget->GetPaintSpaceGeometry(), FFocusEvent(EFocusCause::Navigation, 0)).GetUserFocusRecepient();
			if (!Next || Next == Widget)
			{
				break;
			}
			Widget = Next.ToSharedRef();
		}
		return Widget;
	}

	TSet<TSharedRef<SWidget>> FindReachable(FHittestGrid& Grid, const TSharedRef<SVirtualWindow>& Window, const TSharedRef<SWidget>& First)
	{
		TSet<TSharedRef<SWidget>> Reached = { Focus(First) };
		TArray<TSharedRef<SWidget>> Open = Reached.Array();
		while (!Open.IsEmpty())
		{
			const TSharedRef<SWidget> From = Open.Pop();
			for (const EUINavigation Direction : { EUINavigation::Left, EUINavigation::Right, EUINavigation::Up, EUINavigation::Down })
			{
				const TSharedPtr<SWidget> Target = Navigate(Grid, Window, From, Direction);
				if (!Target)
				{
					continue;
				}
				const TSharedRef<SWidget> Next = Focus(Target.ToSharedRef());
				if (!Reached.Contains(Next))
				{
					Reached.Add(Next);
					Open.Add(Next);
				}
			}
		}
		return Reached;
	}

	void GatherFocusable(const FHittestGrid& Grid, const TSharedRef<SWidget>& Widget, TArray<TSharedRef<SWidget>>& OutWidgets)
	{
		if (!Widget->IsEnabled() || !Widget->GetVisibility().IsVisible())
		{
			return;
		}
		if (Widget->SupportsKeyboardFocus() && Grid.ContainsWidget(&*Widget))
		{
			OutWidgets.Add(Widget);
		}
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			GatherFocusable(Grid, Children->GetChildAt(Index), OutWidgets);
		}
	}

	/** A widget around a reached one counts too: a list is used through its rows. */
	bool IsReached(const TSet<TSharedRef<SWidget>>& Reached, const TSharedRef<SWidget>& Widget)
	{
		for (TSharedRef<SWidget> One : Reached)
		{
			for (TSharedPtr<SWidget> Parent = One; Parent; Parent = Parent->GetParentWidget())
			{
				if (Parent == Widget)
				{
					return true;
				}
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcasePagesTest, "PrismUI.Showcase.Pages", PrismShowcaseTests::Flags)

bool FPrismShowcasePagesTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	UPrismShowcase& Showcase = *Game.Showcase;
	const TSharedRef<SWidget> Slate = Showcase.TakeWidget();
	TestTrue(TEXT("It has pages"), !Showcase.Pages.IsEmpty());
	for (int32 Index = 0; Index < Showcase.Pages.Num(); ++Index)
	{
		const FString Name = Showcase.Pages[Index].Name.ToString();
		// Its words must not land in the translation list of a game that uses the plugin.
		TestTrue(Name + TEXT(": not for translation"), Showcase.Pages[Index].Name.IsCultureInvariant() || !Showcase.Pages[Index].Name.ShouldGatherForLocalization());
		Showcase.ShowPage(Index);
		const UUserWidget* Page = Showcase.GetPage();
		if (!TestNotNull(Name + TEXT(": opens"), Page) || !TestEqual(Name + TEXT(": is the page of its entry"), Page->GetClass(), Showcase.Pages[Index].Widget.Get()))
		{
			continue;
		}
		Page->WidgetTree->ForEachWidget([&](UWidget* Widget)
		{
			if (const UPrismButton* Button = Cast<UPrismButton>(Widget))
			{
				for (const FName Icon : { Button->GetLeadingIconName(), Button->GetTrailingIconName() })
				{
					TestTrue(FString::Printf(TEXT("%s: %s finds the icon %s"), *Name, *Widget->GetName(), *Icon.ToString()),
						Icon.IsNone() || UPrismThemeLibrary::GetActiveTheme(&Showcase)->Icons.Contains(Icon));
				}
			}
		});
		if (const UPrismShowcasePage* ShowcasePage = Cast<UPrismShowcasePage>(Page))
		{
			for (const FName Control : ShowcasePage->SelectedControls)
			{
				const UPrismButtonBase* Button = Page->WidgetTree->FindWidget<UPrismButtonBase>(Control);
				TestTrue(FString::Printf(TEXT("%s: %s looks selected"), *Name, *Control.ToString()), Button && Button->LooksSelected());
			}
			for (const FName Control : ShowcasePage->LoadingControls)
			{
				const UPrismButtonBase* Button = Page->WidgetTree->FindWidget<UPrismButtonBase>(Control);
				TestTrue(FString::Printf(TEXT("%s: %s is loading"), *Name, *Control.ToString()), Button && Button->IsLoading());
			}
		}
	}
	UUserWidget* Last = Showcase.GetPage();
	Showcase.ShowPage(0);
	Showcase.ShowPage(Showcase.Pages.Num() - 1);
	TestTrue(TEXT("A page opened again is the same one"), Showcase.GetPage() == Last);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseSettingsTest, "PrismUI.Showcase.Settings", PrismShowcaseTests::Flags)

bool FPrismShowcaseSettingsTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	UPrismShowcase& Showcase = *Game.Showcase;
	const UPrismTheme* ThemeBefore = UPrismThemeLibrary::GetActiveTheme(&Showcase);
	const float ScaleBefore = UPrismThemeLibrary::GetTextScale();
	const bool bMotionBefore = UPrismThemeLibrary::IsMotionReduced();
	{
		const TSharedRef<SWidget> Slate = Showcase.TakeWidget();
		TestTrue(TEXT("The first theme is on"), UPrismThemeLibrary::GetActiveTheme(&Showcase) == Showcase.Themes[0].Get());
		for (int32 Index = 0; Index < Showcase.Themes.Num(); ++Index)
		{
			Game.Find<UPrismSelect>(TEXT("ThemeSelect"))->SetSelectedIndex(Index);
			TestTrue(FString::Printf(TEXT("Theme %d is on"), Index), Showcase.Themes[Index].Get() && UPrismThemeLibrary::GetActiveTheme(&Showcase) == Showcase.Themes[Index].Get());
		}
		const int32 Largest = Showcase.TextSizes.Num() - 1;
		UPrismStepper* TextSize = Game.Find<UPrismStepper>(TEXT("TextSizeStepper"));
		TestTrue(TEXT("The text size starts at the game's"), FMath::IsNearlyEqual(Showcase.TextSizes[TextSize->GetSelectedIndex()], ScaleBefore));
		TextSize->SetSelectedIndex(Largest);
		TestEqual(TEXT("The text size"), UPrismThemeLibrary::GetTextScale(), Showcase.TextSizes[Largest]);
		TestEqual(TEXT("It is written the same way in every language"), TextSize->GetDisplayText().ToString(), FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Showcase.TextSizes[Largest] * 100.f)));
		Game.Find<UPrismSwitch>(TEXT("ReducedMotionSwitch"))->SetIsChecked(!bMotionBefore);
		TestEqual(TEXT("Reduced motion"), UPrismThemeLibrary::IsMotionReduced(), !bMotionBefore);
	}
	TestTrue(TEXT("Closed, it gives the theme back"), UPrismThemeLibrary::GetActiveTheme(&Showcase) == ThemeBefore);
	TestEqual(TEXT("Closed, it gives the text size back"), UPrismThemeLibrary::GetTextScale(), ScaleBefore);
	TestEqual(TEXT("Closed, it gives the motion back"), UPrismThemeLibrary::IsMotionReduced(), bMotionBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseElementsTest, "PrismUI.Showcase.EveryElement", PrismShowcaseTests::Flags)

bool FPrismShowcaseElementsTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	UPrismShowcase& Showcase = *Game.Showcase;
	const TSharedRef<SWidget> Slate = Showcase.TakeWidget();
	// Only the pages count: the frame around them is not an example.
	TSet<const UClass*> Shown;
	for (int32 Index = 0; Index < Showcase.Pages.Num(); ++Index)
	{
		Showcase.ShowPage(Index);
		if (const UUserWidget* Page = Showcase.GetPage())
		{
			Page->WidgetTree->ForEachWidget([&Shown](UWidget* Widget) { Shown.Add(Widget->GetClass()); });
		}
	}
	// What a page cannot hold: the parts that other elements make for themselves, and the dialog, which a button of the
	// Overlays page opens.
	const TSet<const UClass*> Elsewhere = {
		UPrismActionButton::StaticClass(), UPrismDialog::StaticClass(), UPrismLoadingFill::StaticClass(), UPrismSectionToggle::StaticClass(),
		UPrismSelectAnchor::StaticClass(), UPrismSelectEntry::StaticClass(), UPrismSelectHeader::StaticClass(), UPrismSelectList::StaticClass(),
		UPrismSelectMenu::StaticClass(), UPrismStepperArrow::StaticClass(), UPrismStepperPips::StaticClass() };
	int32 Count = 0;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		// A test's own widgets are in the module too: they are transient.
		if (It->IsChildOf<UWidget>() && It->GetOutermost() == UPrismShape::StaticClass()->GetOutermost() && !It->HasAnyClassFlags(CLASS_Abstract | CLASS_Transient) && !Elsewhere.Contains(*It))
		{
			++Count;
			TestTrue(FString::Printf(TEXT("%s is on a page of the showcase"), *It->GetName()), Shown.Contains(*It));
		}
	}
	TestTrue(TEXT("There are elements to look for"), Count > 30);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseListsTest, "PrismUI.Showcase.Lists", PrismShowcaseTests::Flags)

bool FPrismShowcaseListsTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Game.Showcase->TakeWidget();
	const UPrismShowcaseListsPage* Page = Game.Open<UPrismShowcaseListsPage>();
	if (!TestNotNull(TEXT("The page opens"), Page))
	{
		return false;
	}
	const UWidgetTree& Tree = *Page->WidgetTree;
	TestEqual(TEXT("The list has the items"), Tree.FindWidget<UPrismListView>(TEXT("ItemList"))->GetNumItems(), Page->Items.Num());
	TestEqual(TEXT("So have the tiles"), Tree.FindWidget<UPrismTileView>(TEXT("ItemTiles"))->GetNumItems(), Page->Items.Num());

	Tree.FindWidget<UPrismTabBar>(TEXT("Tabs"))->SetSelectedIndex(2);
	TestEqual(TEXT("A tab turns the switcher's page"), Tree.FindWidget<UWidgetSwitcher>(TEXT("TabPages"))->GetActiveWidgetIndex(), 2);

	const UPrismReveal* Details = Tree.FindWidget<UPrismReveal>(TEXT("Details"));
	const UPrismButton* DetailsButton = Tree.FindWidget<UPrismButton>(TEXT("DetailsButton"));
	TestTrue(TEXT("The reveal starts open"), Details->IsOpen());
	DetailsButton->OnClicked().Broadcast();
	TestFalse(TEXT("Its button closes it"), Details->IsOpen());
	DetailsButton->OnClicked().Broadcast();
	TestTrue(TEXT("...and opens it"), Details->IsOpen());

	const UPrismScreenStack* Screens = Tree.FindWidget<UPrismScreenStack>(TEXT("Screens"));
	TestEqual(TEXT("The stack has its first screen"), Screens->GetNumWidgets(), 1);
	CastChecked<UPrismShowcaseScreen>(Screens->GetWidgetList()[0])->GetNextButton()->OnClicked().Broadcast();
	if (TestEqual(TEXT("It opens another one"), Screens->GetNumWidgets(), 2))
	{
		const UCommonActivatableWidget* First = Screens->GetWidgetList()[0];
		const UCommonActivatableWidget* Second = Screens->GetWidgetList()[1];
		TestEqual(TEXT("The second one says which it is"), Second->WidgetTree->FindWidget<UPrismText>(TEXT("Title"))->GetText().ToString(), FString(TEXT("Screen 2")));
		TestTrue(TEXT("...and has a button to go back"), Second->WidgetTree->FindWidget<UPrismButton>(TEXT("BackButton"))->IsVisible());
		TestEqual(TEXT("The first one leaves Back to the showcase"), First->GetActionBindings().Num(), 0);
		TestEqual(TEXT("The second takes it"), Second->GetActionBindings().Num(), 1);
	}
	Game.Showcase->ShowPage(0);
	TestEqual(TEXT("Leaving the page closes its screens"), Screens->GetNumWidgets(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseSampleTest, "PrismUI.Showcase.Sample", PrismShowcaseTests::Flags)

bool FPrismShowcaseSampleTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Game.Showcase->TakeWidget();
	const UPrismShowcaseSamplePage* Page = Game.Open<UPrismShowcaseSamplePage>();
	if (!TestNotNull(TEXT("The page opens"), Page))
	{
		return false;
	}
	const UWidgetTree& Tree = *Page->WidgetTree;
	UPrismTileView* Bag = Tree.FindWidget<UPrismTileView>(TEXT("Bag"));
	const UPrismText* ItemName = Tree.FindWidget<UPrismText>(TEXT("ItemName"));
	const UPrismButton* Equip = Tree.FindWidget<UPrismButton>(TEXT("EquipButton"));
	const UPrismButton* Drop = Tree.FindWidget<UPrismButton>(TEXT("DropButton"));
	TestEqual(TEXT("Empty places fill the bag"), Bag->GetNumItems(), Page->Places);
	TestEqual(TEXT("The first item is looked at"), ItemName->GetText().ToString(), Page->Items[0].Name.ToString());

	Equip->OnClicked().Broadcast();
	TestEqual(TEXT("An item that is on can be taken off"), Equip->GetLabelText().ToString(), FString(TEXT("Take off")));

	const int32 Several = Page->Items.IndexOfByPredicate([](const FPrismShowcaseItemData& Item) { return Item.Count > 1; });
	if (TestTrue(TEXT("The bag has several of something"), Several != INDEX_NONE))
	{
		Bag->SetSelectedIndex(Several);
		TestEqual(TEXT("Another item is looked at"), ItemName->GetText().ToString(), Page->Items[Several].Name.ToString());
		TestEqual(TEXT("...which is not on"), Equip->GetLabelText().ToString(), FString(TEXT("Equip")));
		const UPrismShowcaseItem* Item = Bag->GetSelectedItem<UPrismShowcaseItem>();
		for (int32 Left = Page->Items[Several].Count - 1; Left > 0; --Left)
		{
			Drop->OnClicked().Broadcast();
			TestEqual(TEXT("One less"), Item->Data.Count, Left);
		}
		Game.Showcase->ShowPage(0);
		Game.Open<UPrismShowcaseSamplePage>();
		TestEqual(TEXT("The page opens again as it was left"), ItemName->GetText().ToString(), Page->Items[Several].Name.ToString());
		Drop->OnClicked().Broadcast();
		TestTrue(TEXT("The last one leaves an empty place"), Item->IsEmpty());
		TestFalse(TEXT("...with nothing to drop"), Drop->GetIsEnabled());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseReachableTest, "PrismUI.Showcase.Reachable", PrismShowcaseTests::Flags)

/** Everything a mouse can use on a page, the arrow keys can reach from the page list. */
bool FPrismShowcaseReachableTest::RunTest(const FString& Parameters)
{
	PrismShowcaseTests::FGame Game;
	if (!TestNotNull(TEXT("The showcase loads"), Game.Showcase.Get()))
	{
		return false;
	}
	UPrismShowcase& Showcase = *Game.Showcase;
	const float ScaleBefore = UPrismThemeLibrary::GetTextScale();
	const UPrismTheme* ThemeBefore = UPrismThemeLibrary::GetActiveTheme(&Showcase);
	{
		const FVector2D WindowSize(1920.0, 1080.0);
		const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
		Window->SetContent(Showcase.TakeWidget());
		const UWidget* FirstTarget = Showcase.GetDesiredFocusTarget();
		if (TestNotNull(TEXT("The showcase has a first focus"), FirstTarget))
		{
			// Larger text moves things: what was side by side may no longer be.
			for (const float Scale : { 1.0f, 1.5f })
			{
				UPrismThemeLibrary::SetTextScale(Scale);
				for (int32 Index = 0; Index < Showcase.Pages.Num(); ++Index)
				{
					Showcase.ShowPage(Index);
					FHittestGrid Grid;
					// More than once: a list makes its rows while it is painted.
					for (int32 Frame = 0; Frame < 4; ++Frame)
					{
						PrismShowcaseTests::Paint(Window, Grid, WindowSize);
					}
					const TSet<TSharedRef<SWidget>> Reached = PrismShowcaseTests::FindReachable(Grid, Window, FirstTarget->GetCachedWidget().ToSharedRef());
					TArray<TSharedRef<SWidget>> Focusable;
					PrismShowcaseTests::GatherFocusable(Grid, Showcase.GetPage()->TakeWidget(), Focusable);
					for (const TSharedRef<SWidget>& Widget : Focusable)
					{
						TestTrue(FString::Printf(TEXT("%s, text %.0f%%: the arrow keys reach %s"), *Showcase.Pages[Index].Name.ToString(), Scale * 100.0f,
							*FReflectionMetaData::GetWidgetDebugInfo(*Widget)), PrismShowcaseTests::IsReached(Reached, Widget));
					}
				}
			}
		}
	}
	UPrismThemeLibrary::SetTextScale(ScaleBefore);
	UPrismThemeLibrary::SetActiveTheme(&Showcase, const_cast<UPrismTheme*>(ThemeBefore));
	return true;
}

#endif
