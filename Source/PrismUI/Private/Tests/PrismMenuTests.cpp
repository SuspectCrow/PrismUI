#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Styles/PrismMenuStyle.h"
#include "Tests/PrismMenuTestListener.h"
#include "Tests/PrismStyleTestCommon.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismKeyHint.h"
#include "Widgets/PrismMenu.h"
#include "Widgets/PrismMenuRow.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTooltipPresenter.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Lets the tests look at what a menu keeps to itself. */
struct FPrismMenuTestAccess
{
	static FVector2D ComputePosition(const FVector2D& Min, const FVector2D& Max, bool bBeside, float Offset = 0.f)
	{
		return UPrismMenu::ComputePosition(FBox2D(Min, Max), Size, Screen, bBeside, Offset);
	}

	/** What the submenu timer does when its time has come. */
	static void EndSubmenuDelay(UPrismMenu& Menu) { Menu.SyncSubmenu(); }
	static bool HasSubmenuTimer(const UPrismMenu& Menu) { return Menu.SubmenuTimer.IsValid(); }
	static const UPrismTooltipPresenter* GetTooltip(const UPrismMenu& Menu) { return Menu.TooltipPresenter; }

	static inline const FVector2D Size = FVector2D(200.0, 300.0);
	static inline const FVector2D Screen = FVector2D(1920.0, 1080.0);
};

namespace PrismMenuTestsPrivate
{
	UWorld* FindAnyWorld()
	{
		for (const FWorldContext& Context : GEngine->GetWorldContexts())
		{
			if (Context.World())
			{
				return Context.World();
			}
		}
		return nullptr;
	}

	FReply PressKey(UPrismMenu& Menu, const FKey& Key, bool bShift = false, bool bRepeat = false)
	{
		const FModifierKeysState Modifiers(bShift, false, false, false, false, false, false, false, false);
		const TSharedPtr<SWidget> Slate = Menu.GetCachedWidget();
		return !Slate ? FReply::Unhandled() : Slate->OnPreviewKeyDown(FGeometry(), FKeyEvent(Key, Modifiers, 0, bRepeat, 0, 0));
	}

	/**
	 * The menu of an item in a bag: 0 heading, 1 Equip, 2 Send (3 rows), 3 Split (cannot be), 4 Favourite (check),
	 * 5 separator, 6 Drop (danger, X).
	 */
	TArray<UPrismMenuItem*> MakeBagItems()
	{
		TArray<UPrismMenuItem*> Items;
		Items.Add(UPrismMenuItem::MakePrismMenuHeading(INVTEXT("Old sword")));
		Items.Add(UPrismMenuItem::MakePrismMenuItem(TEXT("Equip"), INVTEXT("Equip"), NAME_None));
		Items.Add(UPrismMenuItem::MakePrismSubmenu(INVTEXT("Send"), NAME_None, {
			UPrismMenuItem::MakePrismMenuItem(TEXT("SendChest"), INVTEXT("Chest"), NAME_None),
			UPrismMenuItem::MakePrismMenuItem(TEXT("SendDeniz"), INVTEXT("Deniz"), NAME_None) }));
		Items.Add(UPrismMenuItem::MakePrismMenuItem(TEXT("Split"), INVTEXT("Split"), NAME_None, /*bDanger*/ false, /*bEnabled*/ false, INVTEXT("Only one piece")));
		Items.Add(UPrismMenuItem::MakePrismMenuCheck(TEXT("Favourite"), INVTEXT("Favourite"), /*bChecked*/ false));
		Items.Add(UPrismMenuItem::MakePrismMenuSeparator());
		Items.Add(UPrismMenuItem::MakePrismMenuItem(TEXT("Drop"), INVTEXT("Drop"), NAME_None, /*bDanger*/ true));
		Items.Last()->Key = EKeys::X;
		return Items;
	}

	/** An open menu that is not on a viewport, as the editor's world has none. */
	struct FTestMenu
	{
		explicit FTestMenu(UWorld* World, UPrismMenuStyle* Style = nullptr)
			: Items(MakeBagItems())
			, Menu(CreateWidget<UPrismMenu>(World, UPrismMenu::StaticClass()))
			, Listener(NewObject<UPrismMenuTestListener>(GetTransientPackage()))
		{
			Menu->Setup(Items, Style, NAME_None, nullptr);
			// Held, as the viewport holds it: a menu whose Slate widget goes has been taken away, and closes.
			Slate = Menu->TakeWidget();
			Menu->OnItemChosen.AddDynamic(Listener.Get(), &UPrismMenuTestListener::HandleChosen);
			Menu->OnClosed.AddDynamic(Listener.Get(), &UPrismMenuTestListener::HandleClosed);
		}

		bool IsLit(int32 Index, EPrismWidgetState State) const { return EnumHasAnyFlags(Menu->GetRow(Index)->GetBackground()->GetStateFlags(), State); }

		TArray<UPrismMenuItem*> Items;
		TStrongObjectPtr<UPrismMenu> Menu;
		TSharedPtr<SWidget> Slate;
		TStrongObjectPtr<UPrismMenuTestListener> Listener;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuKeysTest, "PrismUI.Menu.Keys", PrismTests::Flags)
bool FPrismMenuKeysTest::RunTest(const FString& Parameters)
{
	using namespace PrismMenuTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the menu in"), World))
	{
		return false;
	}
	FTestMenu Test(World);
	UPrismMenu& Menu = *Test.Menu;
	TestTrue(TEXT("A heading and a separator are not rows"), !Menu.GetRow(0) && !Menu.GetRow(5) && Menu.GetRow(1) && Menu.GetRow(6));
	TestEqual(TEXT("Nothing is highlighted yet"), Menu.GetHighlightedIndex(), INDEX_NONE);

	PressKey(Menu, EKeys::Down);
	TestEqual(TEXT("Down starts at the first row, past the heading"), Menu.GetHighlightedIndex(), 1);
	TestTrue(TEXT("...which lights up"), Test.IsLit(1, EPrismWidgetState::Hovered));
	PressKey(Menu, EKeys::Up);
	TestEqual(TEXT("Up goes round to the last"), Menu.GetHighlightedIndex(), 6);
	TestFalse(TEXT("...and the first goes out"), Test.IsLit(1, EPrismWidgetState::Hovered));
	PressKey(Menu, EKeys::Tab, /*bShift*/ true);
	TestEqual(TEXT("Shift+Tab goes up, past the separator"), Menu.GetHighlightedIndex(), 4);
	PressKey(Menu, EKeys::Tab);
	PressKey(Menu, EKeys::Gamepad_DPad_Down);
	PressKey(Menu, EKeys::Gamepad_DPad_Down);
	PressKey(Menu, EKeys::Gamepad_DPad_Down);
	TestEqual(TEXT("Tab and the gamepad go down and round"), Menu.GetHighlightedIndex(), 3);

	TestTrue(TEXT("A row that cannot be chosen lights up too, in its disabled look"), Test.IsLit(3, EPrismWidgetState::Disabled) && Test.IsLit(3, EPrismWidgetState::Focused));
	const UPrismTooltipPresenter* Tooltip = FPrismMenuTestAccess::GetTooltip(Menu);
	TestEqual(TEXT("...and says why"), Tooltip ? Tooltip->GetSettings().Content.Body.ToString() : FString(), FString(TEXT("Only one piece")));
	PressKey(Menu, EKeys::Enter);
	TestEqual(TEXT("Enter does nothing there"), Test.Listener->Take(), FString());
	TestTrue(TEXT("...and the menu stays"), Menu.IsOpen());

	PressKey(Menu, EKeys::Down);
	PressKey(Menu, EKeys::Enter);
	TestEqual(TEXT("A check row is told"), Test.Listener->Take(), FString(TEXT("Favourite")));
	TestTrue(TEXT("...turned on"), Test.Items[4]->bChecked && Test.IsLit(4, EPrismWidgetState::Selected) && EnumHasAnyFlags(Menu.GetRow(4)->GetCheckMark()->GetStateFlags(), EPrismWidgetState::Selected));
	TestTrue(TEXT("...and leaves the menu open"), Menu.IsOpen());
	PressKey(Menu, EKeys::Enter, /*bShift*/ false, /*bRepeat*/ true);
	TestTrue(TEXT("A held Enter does not turn it again"), Test.Items[4]->bChecked);
	PressKey(Menu, EKeys::SpaceBar);
	TestFalse(TEXT("Space turns it off"), Test.Items[4]->bChecked);
	Test.Listener->Take();

	PressKey(Menu, EKeys::Up);
	PressKey(Menu, EKeys::Up);
	PressKey(Menu, EKeys::Up);
	TestEqual(TEXT("Back on the first row"), Menu.GetHighlightedIndex(), 1);
	PressKey(Menu, EKeys::Enter);
	TestEqual(TEXT("A row is chosen, then the menu has closed"), Test.Listener->Take(), FString(TEXT("Equip, closed")));
	TestFalse(TEXT("It is closed"), Menu.IsOpen());
	PressKey(Menu, EKeys::Enter);
	Menu.Close();
	TestEqual(TEXT("...once"), Test.Listener->Take(), FString());

	FTestMenu Cancelled(World);
	PressKey(*Cancelled.Menu, EKeys::Escape, /*bShift*/ false, /*bRepeat*/ true);
	TestTrue(TEXT("A held Escape leaves it open"), Cancelled.Menu->IsOpen());
	PressKey(*Cancelled.Menu, EKeys::Escape);
	TestEqual(TEXT("Escape closes it with nothing chosen"), Cancelled.Listener->Take(), FString(TEXT("closed")));

	FTestMenu ByKey(World);
	TestFalse(TEXT("A key of no row is left to others"), PressKey(*ByKey.Menu, EKeys::W).IsEventHandled());
	TestTrue(TEXT("The key on a row is taken"), PressKey(*ByKey.Menu, EKeys::X).IsEventHandled());
	TestEqual(TEXT("...and chooses that row"), ByKey.Listener->Take(), FString(TEXT("Drop, closed")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuDefaultStyleTest, "PrismUI.Menu.DefaultStyle", PrismTests::Flags)
bool FPrismMenuDefaultStyleTest::RunTest(const FString& Parameters)
{
	using namespace PrismMenuTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the menu in"), World))
	{
		return false;
	}
	// The editor's world has no game viewport to put a submenu on, which the engine warns about each time.
	AddExpectedMessage(TEXT("does not have a World"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	constexpr float FromTheme = 611.f;
	constexpr float FromParent = 722.f;
	const TStrongObjectPtr<UPrismTheme> Theme(PrismStyleTests::MakeTheme(UPrismTheme::GetBuiltInTheme()));
	const TStrongObjectPtr<UPrismMenuStyle> Default(NewObject<UPrismMenuStyle>(GetTransientPackage()));
	const TStrongObjectPtr<UPrismMenuStyle> Own(NewObject<UPrismMenuStyle>(GetTransientPackage()));
	Default->Look.MinWidth = FromTheme;
	Own->Look.MinWidth = FromParent;
	Theme->Styles.Add(TEXT("Menu.Default"), Default.Get());
	const PrismStyleTests::FScopedDefaultTheme Scope(Theme.Get());
	for (UPrismMenuStyle* Style : { static_cast<UPrismMenuStyle*>(nullptr), Own.Get() })
	{
		FTestMenu Test(World, Style);
		TestEqual(Style ? TEXT("A style given to the menu") : TEXT("Without one: the theme's"), Test.Menu->GetEffectiveLook().MinWidth, Style ? FromParent : FromTheme);
		PressKey(*Test.Menu, EKeys::Down);
		PressKey(*Test.Menu, EKeys::Down);
		PressKey(*Test.Menu, EKeys::Right);
		if (TestNotNull(TEXT("The submenu opens"), Test.Menu->GetSubmenu()))
		{
			TestEqual(TEXT("...with the look of its menu"), Test.Menu->GetSubmenu()->GetEffectiveLook().MinWidth, Style ? FromParent : FromTheme);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuSubmenusTest, "PrismUI.Menu.Submenus", PrismTests::Flags)
bool FPrismMenuSubmenusTest::RunTest(const FString& Parameters)
{
	using namespace PrismMenuTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the menu in"), World))
	{
		return false;
	}
	// The editor's world has no game viewport to put a submenu or a tooltip on, which the engine warns about each time.
	AddExpectedMessage(TEXT("does not have a World"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
	using FAccess = FPrismMenuTestAccess;
	{
		FTestMenu Test(World);
		UPrismMenu& Menu = *Test.Menu;
		PressKey(Menu, EKeys::Down);
		PressKey(Menu, EKeys::Right);
		TestNull(TEXT("Right on a row without a submenu does nothing"), Menu.GetSubmenu());
		PressKey(Menu, EKeys::Down);
		TestNull(TEXT("The keys pass a submenu without opening it"), Menu.GetSubmenu());
		PressKey(Menu, EKeys::Right);
		const UPrismMenu* Submenu = Menu.GetSubmenu();
		if (!TestNotNull(TEXT("Right opens it"), Submenu))
		{
			return false;
		}
		TestEqual(TEXT("...with its first row highlighted"), Submenu->GetHighlightedIndex(), 0);
		TestTrue(TEXT("...while its row stays lit"), Test.IsLit(2, EPrismWidgetState::Hovered));
		TestTrue(TEXT("It is part of the first menu"), Menu.GetActiveMenu() == Submenu && Submenu->GetThemeParent() == &Menu && &Submenu->GetEffectiveLook() == &Menu.GetEffectiveLook());
		PressKey(Menu, EKeys::Down);
		TestEqual(TEXT("The keys move in the submenu now"), Submenu->GetHighlightedIndex(), 1);
		TestEqual(TEXT("...and not in the first menu"), Menu.GetHighlightedIndex(), 2);
		PressKey(Menu, EKeys::Left);
		TestTrue(TEXT("Left closes the submenu only"), !Menu.GetSubmenu() && !Submenu->IsOpen() && Menu.IsOpen() && Menu.GetActiveMenu() == &Menu);
		PressKey(Menu, EKeys::Left);
		TestTrue(TEXT("Left does not close the first menu"), Menu.IsOpen());
		PressKey(Menu, EKeys::Enter);
		TestTrue(TEXT("Enter opens the submenu too"), Menu.GetSubmenu() && Menu.GetSubmenu()->GetHighlightedIndex() == 0);
		PressKey(Menu, EKeys::Escape);
		TestTrue(TEXT("Back leaves the submenu first"), Menu.IsOpen() && !Menu.GetSubmenu());
		PressKey(Menu, EKeys::Right);
		PressKey(Menu, EKeys::Down);
		TestEqual(TEXT("Nothing was chosen so far"), Test.Listener->Take(), FString());
		PressKey(Menu, EKeys::Enter);
		TestEqual(TEXT("A row of the submenu is told by the first menu"), Test.Listener->Take(), FString(TEXT("SendDeniz, closed")));
		TestTrue(TEXT("Both are closed"), !Menu.IsOpen() && !Menu.GetSubmenu());
	}
	{
		// The pointer.
		FTestMenu Test(World);
		UPrismMenu& Menu = *Test.Menu;
		Menu.PointAt(1, FVector2D(10.0, 10.0));
		TestFalse(TEXT("A row without a submenu waits for nothing"), FAccess::HasSubmenuTimer(Menu));
		Menu.PointAt(2, FVector2D(10.0, 50.0));
		TestTrue(TEXT("A submenu waits a moment"), !Menu.GetSubmenu() && FAccess::HasSubmenuTimer(Menu));
		FAccess::EndSubmenuDelay(Menu);
		UPrismMenu* Submenu = Menu.GetSubmenu();
		if (!TestNotNull(TEXT("...and opens"), Submenu))
		{
			return false;
		}
		TestEqual(TEXT("...with nothing highlighted in it"), Submenu->GetHighlightedIndex(), INDEX_NONE);
		TestTrue(TEXT("The keys are still in the first menu"), Menu.GetActiveMenu() == &Menu);

		// On the way to the submenu the pointer crosses the next row.
		Menu.PointAt(3, FVector2D(60.0, 90.0));
		TestTrue(TEXT("Another row does not close it at once"), Menu.GetSubmenu() == Submenu && FAccess::HasSubmenuTimer(Menu));
		Submenu->PointAt(1, FVector2D(210.0, 92.0));
		TestTrue(TEXT("In the submenu: it stays"), Menu.GetSubmenu() == Submenu && !FAccess::HasSubmenuTimer(Menu));
		TestEqual(TEXT("...and its row is lit again"), Menu.GetHighlightedIndex(), 2);
		TestTrue(TEXT("The keys are in the submenu now"), Menu.GetActiveMenu() == Submenu);

		Menu.PointAt(4, FVector2D(60.0, 120.0));
		TestEqual(TEXT("Back in the first menu: one highlight"), Submenu->GetHighlightedIndex(), INDEX_NONE);
		FAccess::EndSubmenuDelay(Menu);
		TestNull(TEXT("...and the submenu closes after a moment"), Menu.GetSubmenu());

		Menu.PointAt(2, FVector2D(60.0, 50.0));
		Menu.PressRow(2);
		Menu.ReleaseRow(2);
		TestTrue(TEXT("A click opens the submenu without waiting"), Menu.GetSubmenu() && !FAccess::HasSubmenuTimer(Menu));
		Menu.GetSubmenu()->ReleaseRow(0);
		TestTrue(TEXT("A release that was pressed elsewhere chooses nothing"), Menu.IsOpen());
		PressKey(Menu, EKeys::Down);
		TestNull(TEXT("The keys close it when they leave its row"), Menu.GetSubmenu());
		Menu.PointAt(6, FVector2D(60.0, 50.0));
		TestEqual(TEXT("A pointer that rests does not take the highlight from the keys"), Menu.GetHighlightedIndex(), 3);
		Menu.PressRow(6);
		Menu.ReleaseRow(6);
		TestEqual(TEXT("A click chooses"), Test.Listener->Take(), FString(TEXT("Drop, closed")));
	}
	{
		// A language that reads from right to left.
		const TGuardValue<EFlowDirection> RightToLeft(GSlateFlowDirection, EFlowDirection::RightToLeft);
		FTestMenu Test(World);
		PressKey(*Test.Menu, EKeys::Down);
		PressKey(*Test.Menu, EKeys::Down);
		PressKey(*Test.Menu, EKeys::Left);
		TestNotNull(TEXT("Right to left: left opens a submenu"), Test.Menu->GetSubmenu());
		PressKey(*Test.Menu, EKeys::Right);
		TestNull(TEXT("...and right leaves it"), Test.Menu->GetSubmenu());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuPositionTest, "PrismUI.Menu.Position", PrismTests::Flags)
bool FPrismMenuPositionTest::RunTest(const FString& Parameters)
{
	using FAccess = FPrismMenuTestAccess;
	const FBox2D Screen(FVector2D::ZeroVector, FAccess::Screen);
	for (const bool bRightToLeft : { false, true })
	{
		const TGuardValue<EFlowDirection> Direction(GSlateFlowDirection, bRightToLeft ? EFlowDirection::RightToLeft : EFlowDirection::LeftToRight);
		for (const FVector2D& Share : { FVector2D(0.0, 0.0), FVector2D(1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(1.0, 1.0), FVector2D(0.5, 0.5) })
		{
			const FVector2D Point = FAccess::Screen * Share;
			for (const bool bBeside : { false, true })
			{
				const FVector2D Position = FAccess::ComputePosition(Point, Point, bBeside);
				const FBox2D Menu(Position, Position + FAccess::Size);
				TestTrue(FString::Printf(TEXT("%s at %s: %s lies inside the screen"), bBeside ? TEXT("A submenu") : TEXT("A menu"), *Point.ToString(), *Menu.ToString()), Screen.IsInside(Menu.Min) && Screen.IsInside(Menu.Max));
			}
		}
	}
	const FVector2D Middle(900.0, 500.0);
	TestEqual(TEXT("A menu opens down and to the right, with the pointer just inside"), FAccess::ComputePosition(Middle, Middle, false), FVector2D(898.0, 498.0));
	TestEqual(TEXT("No room below: up"), FAccess::ComputePosition(FVector2D(900.0, 1000.0), FVector2D(900.0, 1000.0), false), FVector2D(898.0, 702.0));
	const FVector2D Row(900.0, 540.0);
	TestEqual(TEXT("A submenu is beside its row"), FAccess::ComputePosition(FVector2D(700.0, 500.0), Row, true, -2.f), FVector2D(898.0, 500.0));
	TestEqual(TEXT("No room there: on the other side"), FAccess::ComputePosition(FVector2D(1700.0, 500.0), FVector2D(1900.0, 540.0), true, -2.f), FVector2D(1502.0, 500.0));
	const TGuardValue<EFlowDirection> RightToLeft(GSlateFlowDirection, EFlowDirection::RightToLeft);
	TestEqual(TEXT("Right to left: a menu opens to the left"), FAccess::ComputePosition(Middle, Middle, false), FVector2D(702.0, 498.0));
	TestEqual(TEXT("...and so does a submenu"), FAccess::ComputePosition(FVector2D(700.0, 500.0), Row, true, -2.f), FVector2D(502.0, 500.0));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuStyleTest, "PrismUI.Menu.Style", PrismTests::Flags)
bool FPrismMenuStyleTest::RunTest(const FString& Parameters)
{
	using namespace PrismMenuTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the menu in"), World))
	{
		return false;
	}
	TStrongObjectPtr<UPrismMenuStyle> Style(NewObject<UPrismMenuStyle>(GetTransientPackage()));
	Style->Look.RowTypography = TEXT("Label.Large");
	Style->Look.DangerColor = FPrismColor(FName(TEXT("Warning")));
	FTestMenu Test(World, Style.Get());
	const UPrismMenuRow& Plain = *Test.Menu->GetRow(1);
	const UPrismMenuRow& Danger = *Test.Menu->GetRow(6);
	TestEqual(TEXT("A row has the style's text"), Plain.GetLabel()->GetTypography(), FName(TEXT("Label.Large")));
	TestEqual(TEXT("A dangerous row has the danger colour"), Danger.GetBackground()->GetEffectiveLook().Normal.ContentColor.Token, FName(TEXT("Warning")));
	TestEqual(TEXT("...others the row's"), Plain.GetBackground()->GetEffectiveLook().Normal.ContentColor.Token, FName(TEXT("Text.Primary")));
	TestTrue(TEXT("A key shows on the row that has one"), Danger.GetKeyHint()->IsVisible() && !Plain.GetKeyHint()->IsVisible());
	TestTrue(TEXT("An arrow shows on the row with a submenu"), Test.Menu->GetRow(2)->GetArrow()->IsVisible() && !Plain.GetArrow()->IsVisible());
	TestTrue(TEXT("A check mark shows on a check row"), Test.Menu->GetRow(4)->GetCheckMark()->IsVisible() && !Plain.GetCheckMark()->IsVisible());

	Test.Items[1]->Text = INVTEXT("Take off");
	Test.Items[1]->bEnabled = false;
	Test.Menu->RefreshItems();
	TestEqual(TEXT("A changed text shows after Refresh Items"), Plain.GetLabel()->GetText().ToString(), FString(TEXT("Take off")));
	TestTrue(TEXT("...and that it cannot be chosen now"), Test.IsLit(1, EPrismWidgetState::Disabled));

	// A theme's style, by its name.
	TStrongObjectPtr<UPrismTheme> Theme(NewObject<UPrismTheme>(GetTransientPackage()));
	Theme->Styles.Add(TEXT("Test.Menu"), Style.Get());
	TStrongObjectPtr<UPrismShape> Around(NewObject<UPrismShape>(GetTransientPackage()));
	Around->SetThemeOverride(Theme.Get());
	TStrongObjectPtr<UPrismMenu> Named(CreateWidget<UPrismMenu>(World, UPrismMenu::StaticClass()));
	Named->Setup(Test.Items, nullptr, TEXT("Test.Menu"), Around.Get());
	TestTrue(TEXT("A style name is found in the theme of the widget the menu is for"), &Named->GetEffectiveLook() == &Style->Look);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuSoundsTest, "PrismUI.Menu.Sounds", PrismTests::Flags)
bool FPrismMenuSoundsTest::RunTest(const FString& Parameters)
{
	using namespace PrismMenuTestsPrivate;
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the menu in"), World))
	{
		return false;
	}
	PrismSounds::FScopedRecorder Recorder;
	const auto Press = [&Recorder](UPrismMenu& Menu, const FKey& Key)
	{
		Recorder.Time += 1.0;
		PressKey(Menu, Key);
		return Recorder.Take();
	};
	FTestMenu Test(World);
	TestEqual(TEXT("The highlight moves"), Press(*Test.Menu, EKeys::Down), FString(TEXT("Sound.Hover")));
	TestEqual(TEXT("A row is chosen: one sound"), Press(*Test.Menu, EKeys::Enter), FString(TEXT("Sound.Click")));
	FTestMenu Check(World);
	Press(*Check.Menu, EKeys::Up);
	Press(*Check.Menu, EKeys::Up);
	TestEqual(TEXT("A check row is turned on"), Press(*Check.Menu, EKeys::Enter), FString(TEXT("Sound.Toggle")));
	TestEqual(TEXT("The menu closes"), Press(*Check.Menu, EKeys::Escape), FString(TEXT("Sound.Close")));
	return true;
}

#endif
