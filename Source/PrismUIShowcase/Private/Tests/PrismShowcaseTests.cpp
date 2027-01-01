#include "PrismShowcaseTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Components/WidgetSwitcher.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismUISettings.h"
#include "Framework/Application/SlateApplication.h"
#include "PrismShowcaseListsPage.h"
#include "PrismShowcasePage.h"
#include "PrismShowcaseSamplePage.h"
#include "Widgets/PrismItemDrag.h"
#include "PrismShowcaseScreen.h"
#include "Extensions/UIComponentUserWidgetExtension.h"
#include "Tests/PrismScreenGame.h"
#include "Types/NavigationMetaData.h"
#include "Types/ReflectionMetadata.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/PrismActionBar.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismCarousel.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismLoadingFill.h"
#include "Widgets/PrismMenu.h"
#include "Widgets/PrismMenuComponent.h"
#include "Widgets/PrismMenuRow.h"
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

namespace PrismShowcaseTests
{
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
	// What a page cannot hold: the parts that other elements make for themselves, and the dialog and the menu, which
	// a button of the Overlays page and an item of the sample screen's bag open.
	const TSet<const UClass*> Elsewhere = {
		UPrismActionButton::StaticClass(), UPrismDialog::StaticClass(), UPrismLoadingFill::StaticClass(), UPrismMenu::StaticClass(),
		UPrismMenuRow::StaticClass(), UPrismSectionToggle::StaticClass(),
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
	const UPrismTileView* WeaponSlot = Tree.FindWidget<UPrismTileView>(TEXT("WeaponSlot"));
	TestEqual(TEXT("Equip puts it into the weapon slot"), Cast<UPrismShowcaseItem>(WeaponSlot->GetItemAt(0))->Data.Name.ToString(), Page->Items[0].Name.ToString());
	TestEqual(TEXT("...where it is still looked at"), ItemName->GetText().ToString(), Page->Items[0].Name.ToString());
	TestEqual(TEXT("...and can be taken off"), Equip->GetLabelText().ToString(), FString(TEXT("Take off")));

	const int32 Several = Page->Items.IndexOfByPredicate([](const FPrismShowcaseItemData& Item) { return Item.Count > 1; });
	if (TestTrue(TEXT("The bag has several of something"), Several != INDEX_NONE))
	{
		Bag->SetSelectedIndex(Several);
		TestEqual(TEXT("Another item is looked at"), ItemName->GetText().ToString(), Page->Items[Several].Name.ToString());
		TestTrue(TEXT("...which is no weapon"), !Equip->GetIsEnabled() && Equip->GetLabelText().ToString() == TEXT("Equip"));
		TestNull(TEXT("Only one of the views shows a selection"), WeaponSlot->GetSelectedItem<UObject>());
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

// The bag's menu on a screen, each time with one device only: the mouse, the keyboard and the gamepad.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseBagMenuTest, "PrismUI.Showcase.BagMenu", PrismShowcaseTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismShowcaseBagMenuTest::RunTest(const FString& Parameters)
{
	PrismTests::FScreenGame Game;
	UClass* Class = LoadClass<UPrismShowcase>(nullptr, PrismShowcaseTests::ShowcasePath);
	TStrongObjectPtr<UPrismShowcase> Showcase(Class ? CreateWidget<UPrismShowcase>(Game.Controller, Class) : nullptr);
	if (!TestNotNull(TEXT("The showcase loads"), Showcase.Get()))
	{
		return false;
	}
	Showcase->AddToViewport();
	Showcase->ShowPage(Showcase->Pages.Num() - 1);
	const UPrismShowcaseSamplePage* Page = Cast<UPrismShowcaseSamplePage>(Showcase->GetPage());
	const UUIComponentUserWidgetExtension* Components = Page ? Page->GetExtension<UUIComponentUserWidgetExtension>() : nullptr;
	UPrismMenuComponent* Menu = Components ? Cast<UPrismMenuComponent>(Components->GetComponent(UPrismMenuComponent::StaticClass(), TEXT("Bag"))) : nullptr;
	UPrismTileView* Bag = Page ? Page->WidgetTree->FindWidget<UPrismTileView>(TEXT("Bag")) : nullptr;
	if (!TestTrue(TEXT("The bag has a menu"), Menu && Bag))
	{
		return false;
	}
	const auto GetItem = [Bag](int32 Index) { return Cast<UPrismShowcaseItem>(Bag->GetItemAt(Index)); };
	const auto GetMiddle = [](const UWidget* Widget)
	{
		return Widget ? FVector2D(Widget->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f))) : FVector2D::ZeroVector;
	};
	const auto GetTile = [Bag, &GetItem](int32 Index) { return Bag->GetEntryWidgetFromItem(GetItem(Index)); };
	// The list makes its tiles when it is laid out.
	constexpr int32 MaxFramesToWait = 30;
	for (int32 Frame = 0; Frame < MaxFramesToWait && (!GetTile(2) || GetTile(2)->GetCachedGeometry().GetLocalSize().IsNearlyZero()); ++Frame)
	{
		Game.Tick();
	}
	// Rows of the bag's menu: 0 the name, 1 Equip, 2 Send to, 3 Move, 4 Split, 5 Favorite, 6 a line, 7 Drop.
	const auto GetRow = [Menu](int32 Index) { return Menu->IsMenuOpen() ? Menu->GetMenu()->GetRow(Index) : nullptr; };

	// The mouse: the third item, lamp oil, of which there are several.
	UPrismShowcaseItem* Oil = GetItem(2);
	const int32 OilCount = Oil->Data.Count;
	if (!TestTrue(TEXT("There are several of the third item"), OilCount > 1))
	{
		return false;
	}
	Game.Click(GetMiddle(GetTile(2)), EKeys::RightMouseButton);
	TestTrue(TEXT("A right click on an item opens its menu"), Menu->IsMenuOpen() && Menu->GetListItem() == Oil);
	TestTrue(TEXT("...and selects it"), Bag->GetSelectedItem<UObject>() == Oil);
	Game.Click(GetMiddle(GetRow(5)), EKeys::LeftMouseButton);
	TestTrue(TEXT("Favorite is turned on and the menu stays"), Oil->Data.bFavorite && Menu->IsMenuOpen());
	Game.Click(GetMiddle(GetRow(4)), EKeys::LeftMouseButton);
	TestFalse(TEXT("Split closes it"), Menu->IsMenuOpen());
	TestEqual(TEXT("...and half of them go to an empty place"), GetItem(Page->Items.Num())->Data.Count, OilCount / 2);
	TestEqual(TEXT("...the rest stay"), Oil->Data.Count, OilCount - OilCount / 2);
	Game.Click(GetMiddle(GetTile(Page->Items.Num() + 2)), EKeys::RightMouseButton);
	TestFalse(TEXT("An empty place has no menu"), Menu->IsMenuOpen());

	// The keyboard: the first item, of which there is one. Its menu opens over its tile.
	UPrismShowcaseItem* Sword = GetItem(0);
	Bag->SetSelectedItem(Sword);
	Bag->SetFocus();
	Game.Tick();
	const TSharedPtr<SWidget> BagFocus = Game.GetFocused();
	Game.Press(EKeys::F10, /*bShift*/ true);
	TestTrue(TEXT("Shift+F10 opens the menu of the selected item"), Menu->IsMenuOpen() && Menu->GetListItem() == Sword);
	const FVector2D MenuStart = Menu->IsMenuOpen() ? FVector2D(Menu->GetMenu()->GetPanel()->GetCachedGeometry().GetAbsolutePosition()) : FVector2D::ZeroVector;
	TestTrue(TEXT("...over its tile"), GetTile(0)->GetCachedGeometry().IsUnderLocation(MenuStart));
	TestTrue(TEXT("One thing cannot be split"), GetRow(4) && !GetRow(4)->GetItem()->bEnabled && !GetRow(4)->GetItem()->DisabledReason.IsEmpty());
	Game.Press(EKeys::Down);
	Game.Press(EKeys::Right);
	Game.Press(EKeys::Enter);
	TestTrue(TEXT("A row of Send to is chosen"), !Menu->IsMenuOpen() && Sword->IsEmpty());
	TestTrue(TEXT("The focus is back on the bag"), BagFocus && Game.GetFocused() == BagFocus);

	// The gamepad: the second item.
	UPrismShowcaseItem* Shield = GetItem(1);
	Bag->SetSelectedItem(Shield);
	{
		const TGuardValue<TSoftObjectPtr<UInputAction>> NoAction(GetMutableDefault<UPrismUISettings>()->MenuAction, TSoftObjectPtr<UInputAction>());
		Game.Press(EKeys::Gamepad_FaceButton_Top);
	}
	TestTrue(TEXT("The top face button opens the menu of the selected item"), Menu->IsMenuOpen() && Menu->GetListItem() == Shield);
	Game.Press(EKeys::Gamepad_DPad_Up);
	// CommonUI moves a gamepad's pointer to the middle of what has the focus with the engine's ticker, which does not run in a test.
	Game.App.SetCursorPos(GetMiddle(Menu->GetMenu()));
	Game.Press(EKeys::Gamepad_FaceButton_Bottom);
	TestTrue(TEXT("Drop is chosen"), !Menu->IsMenuOpen() && Shield->IsEmpty());
	TestTrue(TEXT("The focus is back on the bag"), Game.GetFocused() == BagFocus);
	Showcase->RemoveFromParent();
	return true;
}

// The sample screen's items carried from one view to another, and what the page allows.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseBagDragTest, "PrismUI.Showcase.BagDrag", PrismShowcaseTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismShowcaseBagDragTest::RunTest(const FString& Parameters)
{
	PrismTests::FScreenGame Game;
	UClass* Class = LoadClass<UPrismShowcase>(nullptr, PrismShowcaseTests::ShowcasePath);
	TStrongObjectPtr<UPrismShowcase> Showcase(Class ? CreateWidget<UPrismShowcase>(Game.Controller, Class) : nullptr);
	if (!TestNotNull(TEXT("The showcase loads"), Showcase.Get()))
	{
		return false;
	}
	Showcase->AddToViewport();
	Showcase->ShowPage(Showcase->Pages.Num() - 1);
	const UPrismShowcaseSamplePage* Page = Cast<UPrismShowcaseSamplePage>(Showcase->GetPage());
	const UUIComponentUserWidgetExtension* Components = Page ? Page->GetExtension<UUIComponentUserWidgetExtension>() : nullptr;
	const UPrismMenuComponent* Menu = Components ? Cast<UPrismMenuComponent>(Components->GetComponent(UPrismMenuComponent::StaticClass(), TEXT("Bag"))) : nullptr;
	if (!TestNotNull(TEXT("The bag has a menu"), Menu))
	{
		return false;
	}
	UPrismTileView* Bag = Page->WidgetTree->FindWidget<UPrismTileView>(TEXT("Bag"));
	UPrismTileView* Chest = Page->WidgetTree->FindWidget<UPrismTileView>(TEXT("Chest"));
	UPrismTileView* WeaponSlot = Page->WidgetTree->FindWidget<UPrismTileView>(TEXT("WeaponSlot"));
	const auto GetItem = [Bag](int32 Index) { return Cast<UPrismShowcaseItem>(Bag->GetItemAt(Index)); };
	const auto GetTile = [Bag](int32 Index) { return Bag->GetEntryWidgetFromItem(Bag->GetItemAt(Index)); };
	const auto GetMoveRow = [Menu]() { return Menu->IsMenuOpen() ? Menu->GetMenu()->GetRow(3) : nullptr; };
	const auto GetMiddle = [](const UWidget* Widget)
	{
		return Widget ? FVector2D(Widget->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f))) : FVector2D::ZeroVector;
	};
	// The lists make their tiles when they are laid out.
	constexpr int32 MaxFramesToWait = 30;
	for (int32 Frame = 0; Frame < MaxFramesToWait && (!GetTile(2) || GetTile(2)->GetCachedGeometry().GetLocalSize().IsNearlyZero()); ++Frame)
	{
		Game.Tick();
	}
	Game.Tick(3);
	UPrismShowcaseItem* Oil = GetItem(2);

	// Move in the menu: the item is carried with the keys.
	const auto GetData = [](const UPrismTileView* View, int32 Index) { return Cast<UPrismShowcaseItem>(View->GetItemAt(Index))->Data; };
	const auto Drag = [&Game, &GetMiddle](const UPrismTileView* From, int32 FromIndex, const UPrismTileView* To, int32 ToIndex)
	{
		const FVector2D Start = GetMiddle(From->GetEntryWidgetFromItem(From->GetItemAt(FromIndex)));
		const FVector2D End = GetMiddle(To->GetEntryWidgetFromItem(To->GetItemAt(ToIndex)));
		Game.PointAt(Start);
		Game.App.ProcessMouseButtonDownEvent(nullptr, Game.MakePointer(Start, EKeys::LeftMouseButton, true));
		for (const FVector2D& Position : { Start + FVector2D(14.0, 0.0), End })
		{
			const FVector2D Before = Game.App.GetCursorPos();
			Game.App.SetCursorPos(Position);
			Game.App.ProcessMouseMoveEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex, FVector2f(Position), FVector2f(Before), TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::Invalid, 0.f, FModifierKeysState()));
			Game.Tick(3);
		}
		Game.App.ProcessMouseButtonUpEvent(Game.MakePointer(End, EKeys::LeftMouseButton, false));
		Game.Tick(3);
	};
	constexpr int32 Lock = 3;
	Game.Click(GetMiddle(GetTile(Lock)), EKeys::RightMouseButton);
	TestTrue(TEXT("The lock has its menu"), Menu->IsMenuOpen() && Menu->GetListItem() == GetItem(Lock));
	TestEqual(TEXT("...with Move in it"), GetMoveRow() ? GetMoveRow()->GetItem()->Id.ToString() : FString(), FString(TEXT("Move")));
	Game.Click(GetMiddle(GetMoveRow()), EKeys::LeftMouseButton);
	Game.Tick(4);
	TestTrue(TEXT("Move picks the item up"), Bag->GetItemDrag() && Bag->GetItemDrag()->GetItem() == GetItem(Lock));
	// Two lines down the bag is empty, however many tiles a line has.
	Game.Press(EKeys::Down);
	Game.Press(EKeys::Down);
	const int32 LockPlace = Bag->GetItemDrag() ? Bag->GetIndexForItem(Bag->GetItemDrag()->GetTargetItem()) : 0;
	Game.Press(EKeys::Enter);
	TestTrue(TEXT("...and accept puts it into the empty place"), GetItem(Lock)->IsEmpty() && GetData(Bag, LockPlace).Icon == TEXT("Lock"));

	// The same thing in the chest: one pile.
	const int32 OilInBag = Oil->Data.Count;
	const int32 OilInChest = GetData(Chest, 0).Count;
	TestEqual(TEXT("The chest has oil too"), GetData(Chest, 0).Name.ToString(), Oil->Data.Name.ToString());
	Drag(Bag, 2, Chest, 0);
	TestTrue(TEXT("Dragged onto the same thing they are one pile"), Oil->IsEmpty() && GetData(Chest, 0).Count == OilInBag + OilInChest);
	TestTrue(TEXT("...which is looked at now"), Chest->GetSelectedItem<UObject>() == Chest->GetItemAt(0) && !Bag->GetSelectedItem<UObject>());
	Drag(Bag, 4, Chest, 3);
	TestTrue(TEXT("The star map stays in the bag"), !GetItem(4)->IsEmpty() && Cast<UPrismShowcaseItem>(Chest->GetItemAt(3))->IsEmpty());
	Drag(Bag, LockPlace, WeaponSlot, 0);
	TestTrue(TEXT("A lock does not fit into the weapon slot"), Cast<UPrismShowcaseItem>(WeaponSlot->GetItemAt(0))->IsEmpty());
	// A weapon does, and what was there comes back the other way.
	Drag(Bag, 0, WeaponSlot, 0);
	TestEqual(TEXT("A sword does"), GetData(WeaponSlot, 0).Name.ToString(), Page->Items[0].Name.ToString());
	Drag(Chest, 1, WeaponSlot, 0);
	TestTrue(TEXT("Another one takes its place"), GetData(WeaponSlot, 0).Name.EqualTo(Page->ChestItems[1].Name) && GetData(Chest, 1).Name.EqualTo(Page->Items[0].Name));
	Showcase->RemoveFromParent();
	return true;
}

// A menu beside a carousel, each time from the menu to the last page and back with one device only.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismShowcaseCarouselTest, "PrismUI.Showcase.CarouselBesideMenu", PrismShowcaseTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismShowcaseCarouselTest::RunTest(const FString& Parameters)
{
	PrismTests::FScreenGame Game;
	UClass* Class = LoadClass<UPrismShowcase>(nullptr, PrismShowcaseTests::ShowcasePath);
	TStrongObjectPtr<UPrismShowcase> Showcase(Class ? CreateWidget<UPrismShowcase>(Game.Controller, Class) : nullptr);
	if (!TestNotNull(TEXT("The showcase loads"), Showcase.Get()))
	{
		return false;
	}
	Showcase->AddToViewport();
	Showcase->ShowPage(Showcase->Pages.IndexOfByPredicate([](const FPrismShowcasePageEntry& Entry) { return Entry.Name.ToString() == TEXT("Carousel"); }));
	const UUserWidget* Page = Showcase->GetPage();
	UPrismCarousel* News = Page ? Page->WidgetTree->FindWidget<UPrismCarousel>(TEXT("News")) : nullptr;
	if (!TestNotNull(TEXT("The page has its carousel"), News))
	{
		return false;
	}
	const auto GetButton = [Page](const TCHAR* Name) { return Page->WidgetTree->FindWidget<UPrismButton>(Name); };
	const auto GetMiddle = [](const UWidget* Widget)
	{
		return FVector2D(Widget->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
	};
	// Real time: the pages need some to arrive.
	const auto Wait = [&Game]()
	{
		constexpr double Seconds = 0.4;
		for (const double End = FPlatformTime::Seconds() + Seconds; FPlatformTime::Seconds() < End;)
		{
			FPlatformProcess::Sleep(0.01f);
			Game.Tick();
		}
	};
	Wait();

	int32 Clicks = 0;
	GetButton(TEXT("TeamOpen"))->OnClicked().AddLambda([&Clicks]() { ++Clicks; });

	struct FKeys
	{
		const TCHAR* Device;
		FKey Left;
		FKey Right;
		FKey Accept;
	};
	for (const FKeys& Keys : { FKeys{ TEXT("Keyboard"), EKeys::Left, EKeys::Right, EKeys::Enter }, FKeys{ TEXT("Gamepad"), EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_FaceButton_Bottom } })
	{
		const FString Device = Keys.Device;
		const int32 ClicksBefore = Clicks;
		GetButton(TEXT("MenuSettings"))->SetFocus();
		Wait();
		for (const TCHAR* Stop : { TEXT("HarborOpen"), TEXT("ShadowOpen"), TEXT("ShadowTry"), TEXT(""), TEXT("TeamOpen") })
		{
			Game.Press(Keys.Right);
			Wait();
			const UPrismButton* Button = *Stop ? GetButton(Stop) : nullptr;
			TestTrue(FString::Printf(TEXT("%s, right: the focus comes to '%s'"), *Device, Stop), Button ? Button->HasFocusedDescendants() || Button->HasAnyUserFocus() : News->HasAnyUserFocus());
		}
		// CommonUI turns accept into a click where the cursor is, which a game moves to what has the focus.
		Game.PointAt(GetMiddle(GetButton(TEXT("TeamOpen"))));
		Game.Press(Keys.Accept);
		TestEqual(Device + TEXT(": the button on the page is pressed"), Clicks, ClicksBefore + 1);
		for (int32 Step = 0; Step < 5; ++Step)
		{
			Game.Press(Keys.Left);
			Wait();
		}
		TestEqual(Device + TEXT(", left: back to the first page"), News->GetActivePage(), 0);
		bool bOnMenu = false;
		for (const TCHAR* Name : { TEXT("MenuContinue"), TEXT("MenuNewgame"), TEXT("MenuSettings"), TEXT("MenuQuit") })
		{
			const UPrismButton* Button = GetButton(Name);
			bOnMenu |= Button && (Button->HasAnyUserFocus() || Button->HasFocusedDescendants());
		}
		TestTrue(Device + TEXT(", left once more: the focus is on the menu again"), bOnMenu);
	}

	// The mouse: pages beside the active one come to the front when they are clicked.
	const int32 ClicksBefore = Clicks;
	for (int32 Step = 0; Step < 3; ++Step)
	{
		const FGeometry Area = News->GetCachedGeometry();
		Game.Click(FVector2D(Area.LocalToAbsolute(FVector2f(Area.GetLocalSize().X - 20.f, Area.GetLocalSize().Y * 0.75f))), EKeys::LeftMouseButton);
		Wait();
	}
	TestEqual(TEXT("Mouse: three clicks on the next page end on the last one"), News->GetActivePage(), 3);
	Game.Click(GetMiddle(GetButton(TEXT("TeamOpen"))), EKeys::LeftMouseButton);
	TestEqual(TEXT("Mouse: the button on the page is pressed"), Clicks, ClicksBefore + 1);
	TestFalse(TEXT("The player turned pages: they no longer change by themselves"), News->IsAutoAdvancing());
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
