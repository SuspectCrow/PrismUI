#include "Components/NamedSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "Tests/PrismSectionTestCommon.h"
#include "Styles/PrismStyleAsset.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismTabBar.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSectionWidgetTest, "PrismUI.Widgets.Section", PrismTests::Flags)
bool FPrismSectionWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the section in"), World))
	{
		return false;
	}

	// The slot is offered before the widget builds anything: a designer's template never builds its tree.
	UPrismSection* Template = NewObject<UPrismSection>(World);
	TArray<FName> SlotNames;
	Template->GetSlotNames(SlotNames);
	TestTrue(TEXT("A section without a Blueprint names its Content slot from the start"), SlotNames.Contains(UPrismSection::ContentSlotName));

	// Content put in the slot of the template (as the designer does) lands in the slot once the section builds.
	USpacer* Held = NewObject<USpacer>(World);
	Template->SetContentForSlot(UPrismSection::ContentSlotName, Held);
	TestTrue(TEXT("The template keeps the content"), Template->GetContentForSlot(UPrismSection::ContentSlotName) == Held);
	Template->Initialize();
	TestTrue(TEXT("...and the built section holds it in its Content slot"), Template->GetContentSlot() && Template->GetContentSlot()->GetContent() == Held);

	UPrismSection* Section = CreateWidget<UPrismSection>(World, UPrismSection::StaticClass());
	Section->TakeWidget();
	if (!TestTrue(TEXT("The ready layout has a background, a title, a description and a Content slot"),
		Section->GetBackground() && Section->GetTitleText() && Section->GetDescriptionText() && Section->GetContentSlot()))
	{
		return false;
	}
	TestTrue(TEXT("The slot is named Content"), Section->GetContentSlot()->GetFName() == UPrismSection::ContentSlotName);
	USpacer* Later = NewObject<USpacer>(World);
	Section->SetContentForSlot(UPrismSection::ContentSlotName, Later);
	TestTrue(TEXT("Content set at run time goes into the slot"), Section->GetContentSlot()->GetContent() == Later);

	// Texts: an empty one is hidden, and so is the space before it.
	const FPrismSectionLook& Look = Section->GetEffectiveLook();
	TestTrue(TEXT("No title, no description: both hidden"), Section->GetTitleText()->GetVisibility() == ESlateVisibility::Collapsed
		&& Section->GetDescriptionText()->GetVisibility() == ESlateVisibility::Collapsed);
	TestEqual(TEXT("...and no gap above the content"), TopPadding(Section->GetContentSlot()), 0.f);
	Section->SetTitle(FText::FromString(TEXT("Audio")));
	TestEqual(TEXT("The title is shown"), Section->GetTitleText()->GetText().ToString(), FString(TEXT("Audio")));
	TestTrue(TEXT("...and visible"), Section->GetTitleText()->GetVisibility() != ESlateVisibility::Collapsed);
	TestEqual(TEXT("...with the look's gap above the content"), TopPadding(Section->GetContentSlot()), Look.ContentSpacing);
	TestTrue(TEXT("...in the look's typography"), Section->GetTitleText()->GetTypography() == Look.TitleTypography);
	Section->SetDescription(FText::FromString(TEXT("Volume levels")));
	TestTrue(TEXT("A description is shown"), Section->GetDescriptionText()->GetVisibility() != ESlateVisibility::Collapsed);
	TestEqual(TEXT("...the look's gap under the title"), TopPadding(Section->GetDescriptionText()), Look.DescriptionSpacing);

	// Active: the background's Selected look.
	TestFalse(TEXT("A section starts inactive"), Section->IsSectionActive() || Section->GetBackground()->HasState(EPrismWidgetState::Selected));
	Section->SetSectionActive(true, /*bAnimate*/ false);
	TestTrue(TEXT("Active shows the Selected state on the background"), Section->IsSectionActive() && Section->GetBackground()->HasState(EPrismWidgetState::Selected));
	Section->SynchronizeProperties();
	TestTrue(TEXT("...and keeps it through a sync"), Section->GetBackground()->HasState(EPrismWidgetState::Selected));
	Section->SetSectionActive(false, /*bAnimate*/ false);
	TestFalse(TEXT("Inactive again"), Section->GetBackground()->HasState(EPrismWidgetState::Selected));

	// A style asset takes over the look.
	UPrismSectionStyle* Style = NewObject<UPrismSectionStyle>(GetTransientPackage());
	Style->Look.TitleTypography = TEXT("Heading.Large");
	Style->Look.ContentSpacing = 20.f;
	Section->SetStyle(Style);
	TestTrue(TEXT("A style's typography"), Section->GetTitleText()->GetTypography() == FName(TEXT("Heading.Large")));
	TestEqual(TEXT("...and spacing"), TopPadding(Section->GetContentSlot()), 20.f);

	Section->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxSectionsTest, "PrismUI.Widgets.ScrollBoxSections", PrismTests::Flags)
bool FPrismScrollBoxSectionsTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	TArray<TPair<UPrismSection*, int32>> Reports;
	int32 ListChanges = 0;
	Box->OnActiveSectionChangedNative().AddLambda([&Reports](UPrismSection* Section, int32 Index) { Reports.Emplace(Section, Index); });
	Box->OnSectionsChangedNative().AddLambda([&ListChanges]() { ++ListChanges; });

	// Found at every depth, through each section's Named Slot.
	Page.Tick();
	TestTrue(TEXT("The top-level sections, in order"), Box->GetSections() == TArray<UPrismSection*>({ Page.A, Page.B, Page.C, Page.D }));
	TestTrue(TEXT("...and all of them, each followed by its sub-sections"), Box->GetSections(true) == TArray<UPrismSection*>({ Page.A, Page.A1, Page.A2, Page.B, Page.C, Page.D }));
	TestEqual(TEXT("The list was reported once"), ListChanges, 1);
	TestTrue(TEXT("At the top, A is read"), Box->GetActiveSection() == Page.A && Box->GetActiveSectionIndex() == 0);
	TestTrue(TEXT("...and marked active, the others not"), Page.A->IsSectionActive() && !Page.A1->IsSectionActive() && !Page.B->IsSectionActive());
	const float End = Box->GetScrollOffsetOfEnd();
	TestEqual(TEXT("The content scrolls about 900"), End, 900.f, 2.f);

	// Reading on: the deepest section on the line, its parents lit with it.
	Page.ScrollTo(150.f);
	TestTrue(TEXT("In A1, A1 is read"), Box->GetActiveSection() == Page.A1 && Box->GetActiveSectionIndex() == 0);
	TestTrue(TEXT("...A1 and its parent A are active"), Page.A1->IsSectionActive() && Page.A->IsSectionActive() && !Page.A2->IsSectionActive());
	TestTrue(TEXT("...and the change was reported with the top-level index"), Reports.Num() > 0 && Reports.Last().Key == Page.A1 && Reports.Last().Value == 0);
	Page.ScrollTo(550.f);
	TestTrue(TEXT("In A's rows after A2, A2 stays the one read (not A again)"), Box->GetActiveSection() == Page.A2);
	Page.ScrollTo(700.f);
	TestTrue(TEXT("In B, B (index 1)"), Box->GetActiveSection() == Page.B && Box->GetActiveSectionIndex() == 1);
	TestFalse(TEXT("...A is no longer active"), Page.A->IsSectionActive() || Page.A1->IsSectionActive());
	const int32 ReportsBefore = Reports.Num();
	Page.ScrollTo(720.f);
	TestEqual(TEXT("Scrolling within B reports nothing"), Reports.Num(), ReportsBefore);
	Page.ScrollTo(840.f);
	TestTrue(TEXT("Before the end, C, which never reaches the top"), Box->GetActiveSection() == Page.C && Box->GetActiveSectionIndex() == 2);
	Page.ScrollTo(End);
	TestTrue(TEXT("At the end, the short last section D"), Box->GetActiveSection() == Page.D && Box->GetActiveSectionIndex() == 3);

	// Scroll To Section without animation: there at once, and active at once.
	Box->ScrollToSection(Page.A2, /*bAnimate*/ false);
	TestTrue(TEXT("A2 is active as soon as it is asked for"), Box->GetActiveSection() == Page.A2);
	Page.Tick();
	TestEqual(TEXT("...and its start is at the top"), Box->GetScrollOffset(), 300.f, 0.5f);
	TestTrue(TEXT("...still A2"), Box->GetActiveSection() == Page.A2);
	Box->ScrollToSectionIndex(2, /*bAnimate*/ false);
	Page.Tick();
	TestTrue(TEXT("C cannot reach the top: the content stops at its end"), FMath::IsNearlyEqual(Box->GetScrollOffset(), End, 0.5f));
	TestTrue(TEXT("...and C stays active there, though the end belongs to D"), Box->GetActiveSection() == Page.C);
	Page.ScrollTo(700.f);
	TestTrue(TEXT("The player scrolls: reading takes over again (B)"), Box->GetActiveSection() == Page.B);
	Page.ScrollTo(End);
	TestTrue(TEXT("...and the end is D's again"), Box->GetActiveSection() == Page.D);

	// Animated: the target is active from the start, the sections passed on the way are not reported.
	Reports.Reset();
	Box->ScrollToSection(Page.A1);
	TestTrue(TEXT("Animated: it is moving"), Box->IsScrollingToSection());
	TestTrue(TEXT("...A1 was reported at once"), Reports.Num() == 1 && Reports[0].Key == Page.A1);
	Box->AdvanceSectionScroll(0.1f);
	Page.Tick();
	TestTrue(TEXT("...on the way, between D and A1"), Box->GetScrollOffset() > 100.f && Box->GetScrollOffset() < End);
	TestEqual(TEXT("...with nothing else reported"), Reports.Num(), 1);
	Box->AdvanceSectionScroll(1.f);
	TestFalse(TEXT("It arrives"), Box->IsScrollingToSection());
	TestEqual(TEXT("...at A1's start"), Box->GetScrollOffset(), 100.f, 0.5f);
	Page.Tick();
	TestTrue(TEXT("...and A1 is still the one read"), Box->GetActiveSection() == Page.A1 && Reports.Num() == 1);

	// Another scroll during the animation stops it where that scroll put the content.
	Box->ScrollToSection(Page.D);
	Box->AdvanceSectionScroll(0.05f);
	Box->SetScrollOffset(400.f);
	Box->AdvanceSectionScroll(0.05f);
	TestFalse(TEXT("A scroll by the player stops the animation"), Box->IsScrollingToSection());
	TestEqual(TEXT("...and the content stays where the player put it"), Box->GetScrollOffset(), 400.f, 0.5f);
	Page.Tick();
	TestTrue(TEXT("...reading A2 there"), Box->GetActiveSection() == Page.A2);

	// Asked before the sections are measured: it waits for the next tick.
	Box->RefreshSections();
	Box->ScrollToSection(Page.B, /*bAnimate*/ false);
	TestTrue(TEXT("Not measured yet: nothing moves"), Box->GetActiveSection() == Page.A2);
	Page.Tick();
	TestTrue(TEXT("...the next tick scrolls to B"), Box->GetActiveSection() == Page.B);
	Page.Tick();
	TestEqual(TEXT("...to B's start"), Box->GetScrollOffset(), 600.f, 0.5f);

	// Sections added and removed while the game runs.
	UPrismSection* Extra = MakeSection(*World, *Page.Host->WidgetTree, { MakeGap(*Page.Host->WidgetTree, 100.f) });
	const int32 ChangesBefore = ListChanges;
	Box->AddChild(Extra);
	Page.Tick();
	TestEqual(TEXT("An added section is found"), Box->GetSections().Num(), 5);
	TestEqual(TEXT("...and the list change reported"), ListChanges, ChangesBefore + 1);
	Box->RemoveChild(Extra);
	Page.Tick();
	TestEqual(TEXT("A removed one is gone"), Box->GetSections().Num(), 4);
	TestFalse(TEXT("...and not active"), Extra->IsSectionActive());

	Box->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxEndSpaceTest, "PrismUI.Widgets.ScrollBoxEndSpace", PrismTests::Flags)
bool FPrismScrollBoxEndSpaceTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	const FBoolProperty* EndSpace = FindFProperty<FBoolProperty>(UPrismScrollBox::StaticClass(), TEXT("bEndSpaceForSections"));
	if (!TestNotNull(TEXT("End Space For Sections exists"), EndSpace))
	{
		return false;
	}
	Page.Tick();
	TestEqual(TEXT("Off: the content scrolls 900"), Box->GetScrollOffsetOfEnd(), 900.f, 2.f);

	// D starts at 1050 in content 1100 long, in a view 200 long: 150 more lets it reach the top.
	EndSpace->SetPropertyValue_InContainer(Box, true);
	Box->RefreshSections();
	Page.Tick();
	Page.Tick();
	Page.Tick();
	TestEqual(TEXT("On: the content scrolls until D's start reaches the top"), Box->GetScrollOffsetOfEnd(), 1050.f, 2.f);
	Box->ScrollToSection(Page.C, /*bAnimate*/ false);
	Page.Tick();
	TestEqual(TEXT("...C, which could not before, scrolls to the top"), Box->GetScrollOffset(), 950.f, 0.5f);
	Page.ScrollTo(1000.f);
	TestTrue(TEXT("...and is read while its start is above the top"), Box->GetActiveSection() == Page.C);
	Page.ScrollTo(1050.f);
	TestTrue(TEXT("...D at the end"), Box->GetActiveSection() == Page.D);

	// A section added later goes before the space.
	UPrismSection* Extra = MakeSection(*World, *Page.Host->WidgetTree, { MakeGap(*Page.Host->WidgetTree, 100.f) });
	Box->AddChild(Extra);
	Page.Tick();
	Page.Tick();
	Page.Tick();
	TestEqual(TEXT("An added section: the space makes room for it instead"), Box->GetScrollOffsetOfEnd(), 1100.f, 2.f);
	Box->ScrollToSection(Extra, /*bAnimate*/ false);
	Page.Tick();
	TestEqual(TEXT("...and it starts where the content did end (before the space)"), Box->GetScrollOffset(), 1100.f, 0.5f);
	Box->RemoveChild(Extra);

	EndSpace->SetPropertyValue_InContainer(Box, false);
	Box->RefreshSections();
	Page.Tick();
	Page.Tick();
	Page.Tick();
	TestEqual(TEXT("Off again: no space"), Box->GetScrollOffsetOfEnd(), 900.f, 2.f);

	Box->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxFocusSectionTest, "PrismUI.Widgets.ScrollBoxFocusSection", PrismTests::Flags)
bool FPrismScrollBoxFocusSectionTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	Page.Tick();
	Page.ScrollTo(700.f);
	TestTrue(TEXT("Scrolled into B, B is read"), Box->GetActiveSection() == Page.B);

	// Focus moving into A2 (its widget, then something inside it): the path as Slate hands it to the box.
	auto FocusPathInto = [&Page](const UPrismSection* Section)
	{
		const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(100.f, 200.f), FSlateLayoutTransform());
		FArrangedChildren Path(EVisibility::All);
		Path.AddWidget(FArrangedWidget(Page.Slate.ToSharedRef(), Geometry));
		Path.AddWidget(FArrangedWidget(Section->GetCachedWidget().ToSharedRef(), Geometry));
		return FWidgetPath(nullptr, Path);
	};
	Page.Slate->OnFocusChanging(FWeakWidgetPath(), FocusPathInto(Page.A1), FFocusEvent(EFocusCause::Mouse, 0));
	TestTrue(TEXT("A mouse click into A1 leaves B the active one"), Box->GetActiveSection() == Page.B);
	Page.Slate->OnFocusChanging(FWeakWidgetPath(), FocusPathInto(Page.A2), FFocusEvent(EFocusCause::Navigation, 0));
	TestTrue(TEXT("Navigation into A2 makes A2 the active one"), Box->GetActiveSection() == Page.A2);
	TestTrue(TEXT("...with its parent A lit"), Page.A->IsSectionActive() && !Page.B->IsSectionActive());
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("...and it stays while the content does not move, though the line is in B"), Box->GetActiveSection() == Page.A2);
	Page.ScrollTo(720.f);
	TestTrue(TEXT("The player scrolls: reading takes over again (B)"), Box->GetActiveSection() == Page.B);

	Box->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxChosenSectionTest, "PrismUI.Widgets.ScrollBoxChosenSection", PrismTests::Flags)
bool FPrismScrollBoxChosenSectionTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	Page.Tick();
	UPrismTabBar* Tabs = Page.Host->WidgetTree->ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	Tabs->SetLinkedScrollBox(Box);

	// By code.
	Box->SetActiveSection(Page.C);
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("Set from code, C is active and stays it"), Box->GetActiveSection() == Page.C && Page.C->IsSectionActive() && !Page.A->IsSectionActive());
	TestEqual(TEXT("...with its tab selected"), Tabs->GetSelectedIndex(), 2);
	TestEqual(TEXT("...and nothing scrolled"), Box->GetScrollOffset(), 0.f, 0.01f);
	TestFalse(TEXT("...or is about to"), Box->IsScrollingToSection());
	Page.ScrollTo(150.f);
	TestTrue(TEXT("The player scrolls: the section read is active again"), Box->GetActiveSection() == Page.A1);
	Box->SetActiveSection(Page.B);
	Box->SetActiveSection(nullptr);
	Page.Tick();
	TestTrue(TEXT("None returns to the section read"), Box->GetActiveSection() == Page.A1);
	AddExpectedMessage(TEXT("SetActiveSection"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Box->SetActiveSection(Page.Host);
	TestTrue(TEXT("A section of another box changes nothing"), Box->GetActiveSection() == Page.A1);

	// By the pointer, 100 x 200 view, drawn at the screen's origin.
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(100.f, 200.f), FSlateLayoutTransform());
	const auto PointerAt = [](float Y, float Wheel = 0.f)
	{
		const FVector2f Position(50.f, Y);
		return FPointerEvent(0u, FSlateApplication::CursorPointerIndex, Position, Position, TSet<FKey>(), EKeys::Invalid, Wheel, FModifierKeysState());
	};
	Page.Slate->OnMouseMove(Geometry, PointerAt(190.f));
	Page.Tick();
	TestTrue(TEXT("Off by default: the pointer over A2 changes nothing"), Box->GetActiveSection() == Page.A1);

	Box->SetActiveSectionFollowsPointer(true);
	Page.Slate->OnMouseMove(Geometry, PointerAt(180.f));
	Page.Tick();
	TestTrue(TEXT("On: the section under the pointer, A2 (at 330), is active"), Box->GetActiveSection() == Page.A2);
	TestEqual(TEXT("...without a scroll"), Box->GetScrollOffset(), 150.f, 0.5f);
	Page.ScrollTo(500.f);
	TestTrue(TEXT("The content moves under the resting pointer: B (at 680)"), Box->GetActiveSection() == Page.B);
	Page.Slate->OnMouseLeave(PointerAt(300.f));
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("The pointer leaves the box: B stays (the line is in A2)"), Box->GetActiveSection() == Page.B);
	Page.ScrollTo(150.f);
	TestTrue(TEXT("...until the content is scrolled without it"), Box->GetActiveSection() == Page.A1);

	// A section chosen while the pointer rests in the box is not taken back by it.
	Page.Slate->OnMouseMove(Geometry, PointerAt(180.f));
	Page.Tick();
	Box->ScrollToSection(Page.B, /*bAnimate*/ false);
	Page.Slate->OnMouseMove(Geometry, PointerAt(180.f));
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("Scrolled to by code, B is active under a pointer that did not move"), Box->GetActiveSection() == Page.B);
	Page.Slate->OnMouseWheel(Geometry, PointerAt(180.f, -1.f));
	Page.Tick();
	TestTrue(TEXT("The wheel under the resting pointer asks it again (780 and on: B)"), Box->GetActiveSection() == Page.B);

	Tabs->SetLinkedScrollBox(nullptr);
	Box->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTabBarSubTabsTest, "PrismUI.Widgets.TabBarSubTabs", PrismTests::Flags)
bool FPrismTabBarSubTabsTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	// Tabs: A, A1, A2, B, B1, C, D.
	UPrismSection* B1 = MakeSection(*World, *Page.Host->WidgetTree, { MakeGap(*Page.Host->WidgetTree, 40.f) });
	CastChecked<UPanelWidget>(Page.B->GetContentForSlot(UPrismSection::ContentSlotName))->AddChild(B1);
	for (UPrismSection* Sub : { Page.A1, Page.A2, B1 })
	{
		Sub->SetShowAsSubTab(true);
	}
	Page.Tick();
	UWidgetTree& Tree = *Page.Host->WidgetTree;
	const auto Set = [](UPrismTabBar* Tabs, const TCHAR* Name) { FindFProperty<FBoolProperty>(UPrismTabBar::StaticClass(), Name)->SetPropertyValue_InContainer(Tabs, true); };
	// One letter per tab: v shown, - hidden; upper case when it looks selected.
	const auto Read = [](const UPrismTabBar* Tabs)
	{
		FString Result;
		for (int32 Index = 0; Index < Tabs->GetOptionCount(); ++Index)
		{
			const UPrismButtonBase* Tab = Cast<UPrismButtonBase>(Tabs->GetOptionAt(Index));
			const TCHAR* Letter = EnumHasAnyFlags(Tab->GetStateFlags(), EPrismWidgetState::Selected) ? TEXT("V") : TEXT("v");
			Result += Tab->GetVisibility() == ESlateVisibility::Collapsed ? TEXT("-") : Letter;
		}
		return Result;
	};

	UPrismTabBar* Plain = Tree.ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	Plain->SetLinkedScrollBox(Box);
	Box->SetActiveSection(Page.A2);
	TestEqualSensitive(TEXT("By default every tab shows, and only the selected one looks it"), *Read(Plain), TEXT("vvVvvvv"));
	Plain->SetLinkedScrollBox(nullptr);

	UPrismTabBar* Tabs = Tree.ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	Set(Tabs, TEXT("bOnlyActiveSubTabs"));
	Set(Tabs, TEXT("bParentTabsLookSelected"));
	UPrismButtonStyle* SubStyle = NewObject<UPrismButtonStyle>(GetTransientPackage());
	FPrismSubTabLevel Level;
	Level.Style = SubStyle;
	FindFProperty<FArrayProperty>(UPrismTabBar::StaticClass(), TEXT("SubTabLevels"))->ContainerPtrToValuePtr<TArray<FPrismSubTabLevel>>(Tabs)->Add(Level);
	Box->SetActiveSection(Page.A);
	Tabs->SetLinkedScrollBox(Box);
	TestEqualSensitive(TEXT("A read: its sub-tabs show, B's does not"), *Read(Tabs), TEXT("Vvvv-vv"));
	Box->SetActiveSection(Page.A2);
	TestEqualSensitive(TEXT("A2 read: A looks selected with it"), *Read(Tabs), TEXT("VvVv-vv"));
	Box->SetActiveSection(Page.C);
	TestEqualSensitive(TEXT("C read: no sub-tabs"), *Read(Tabs), TEXT("v--v-Vv"));
	Box->SetActiveSection(B1);
	TestEqualSensitive(TEXT("B1 read: its tab, hidden before, shows selected under B"), *Read(Tabs), TEXT("v--VVvv"));

	// The shoulder buttons pass the hidden tabs.
	Tabs->SelectNextTab();
	TestEqual(TEXT("Next from B1 is C"), Tabs->GetSelectedIndex(), 5);
	Tabs->SelectPreviousTab();
	TestEqual(TEXT("Previous from C is B, past B1, which is hidden while C is read"), Tabs->GetSelectedIndex(), 3);
	Tabs->SelectPreviousTab();
	TestEqual(TEXT("...and from there A"), Tabs->GetSelectedIndex(), 0);

	const FObjectProperty* StyleProperty = FindFProperty<FObjectProperty>(UPrismButton::StaticClass(), TEXT("PrismStyle"));
	TestTrue(TEXT("A sub-tab has its level's style"), StyleProperty->GetObjectPropertyValue_InContainer(Tabs->GetOptionAt(1)) == SubStyle);
	TestNull(TEXT("...a top-level tab does not"), StyleProperty->GetObjectPropertyValue_InContainer(Tabs->GetOptionAt(0)));

	// A class of its own for a level.
	UPrismTabBar* Mixed = Tree.ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	Level.EntryClass = UPrismRadioButton::StaticClass();
	FindFProperty<FArrayProperty>(UPrismTabBar::StaticClass(), TEXT("SubTabLevels"))->ContainerPtrToValuePtr<TArray<FPrismSubTabLevel>>(Mixed)->Add(Level);
	Mixed->SetLinkedScrollBox(Box);
	TestTrue(TEXT("A level's Entry Class makes its sub-tabs, and only those"), Mixed->GetOptionAt(1)->IsA<UPrismRadioButton>() && Mixed->GetOptionAt(4)->IsA<UPrismRadioButton>()
		&& Mixed->GetOptionAt(0)->IsA<UPrismButton>() && Mixed->GetOptionAt(3)->IsA<UPrismButton>());

	Mixed->SetLinkedScrollBox(nullptr);
	Tabs->SetLinkedScrollBox(nullptr);
	Box->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTabBarScrollBoxTest, "PrismUI.Widgets.TabBarScrollBox", PrismTests::Flags)
bool FPrismTabBarScrollBoxTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	Page.A->SetTitle(FText::FromString(TEXT("Graphics")));
	Page.B->SetTitle(FText::FromString(TEXT("Audio")));
	Page.C->SetTitle(FText::FromString(TEXT("Controls")));
	Page.D->SetTitle(FText::FromString(TEXT("Language")));
	Page.Tick();

	// A tab bar with no tabs takes one per top-level section, named after it.
	UPrismTabBar* Tabs = Page.Host->WidgetTree->ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	Tabs->SetLinkedScrollBox(Box);
	TestTrue(TEXT("The tabs come from the sections"), Tabs->HasTabsFromSections() && Tabs->GetOptionCount() == 4);
	TestEqual(TEXT("...the tab of the section being read is selected"), Tabs->GetSelectedIndex(), 0);
	TestEqual(TEXT("...and selecting it did not scroll"), Box->GetScrollOffset(), 0.f, 0.5f);

	// Choosing a tab scrolls to its section.
	Tabs->SetSelectedIndex(1);
	TestTrue(TEXT("Choosing Audio makes B the section read"), Box->GetActiveSection() == Page.B && Box->IsScrollingToSection());
	Box->AdvanceSectionScroll(1.f);
	Page.Tick();
	TestFalse(TEXT("...and it arrives"), Box->IsScrollingToSection());
	TestEqual(TEXT("...with Audio still selected"), Tabs->GetSelectedIndex(), 1);

	// Scrolling selects the tab of the section read, without scrolling again.
	Page.ScrollTo(Box->GetScrollOffsetOfEnd());
	TestEqual(TEXT("At the end, Language's tab is selected"), Tabs->GetSelectedIndex(), 3);
	TestFalse(TEXT("...and that started no scroll"), Box->IsScrollingToSection());
	Page.ScrollTo(150.f);
	TestEqual(TEXT("In a sub-section of Graphics, Graphics' tab"), Tabs->GetSelectedIndex(), 0);

	// A section more: one tab more.
	UPrismSection* Extra = MakeSection(*World, *Page.Host->WidgetTree, { MakeGap(*Page.Host->WidgetTree, 100.f) });
	Extra->SetTitle(FText::FromString(TEXT("Accessibility")));
	Box->AddChild(Extra);
	Page.Tick();
	TestEqual(TEXT("A new section gets a tab"), Tabs->GetOptionCount(), 5);
	Box->RemoveChild(Extra);
	Page.Tick();

	// A sub-section with Show As Sub-Tab gets a tab under its parent's; the others still select their parent's tab.
	Page.A1->SetTitle(FText::FromString(TEXT("Display")));
	Page.A1->SetShowAsSubTab(true);
	Box->RefreshSections();
	TestEqual(TEXT("Display gets a tab of its own"), Tabs->GetOptionCount(), 5);
	Page.ScrollTo(150.f);
	TestEqual(TEXT("Reading Display selects its tab, right after Graphics"), Tabs->GetSelectedIndex(), 1);
	Page.ScrollTo(400.f);
	TestEqual(TEXT("Reading A2 (no tab) selects Graphics"), Tabs->GetSelectedIndex(), 0);
	Page.ScrollTo(700.f);
	TestEqual(TEXT("Audio's tab moved one on"), Tabs->GetSelectedIndex(), 2);
	Tabs->SetSelectedIndex(1);
	TestTrue(TEXT("Choosing Display's tab scrolls to Display"), Box->GetActiveSection() == Page.A1 && Box->IsScrollingToSection());
	Box->AdvanceSectionScroll(1.f);
	Page.Tick();
	TestTrue(TEXT("...arrives there (below Graphics' title, past A's first rows) with its tab still selected"), !Box->IsScrollingToSection() && Box->GetScrollOffset() > 100.f && Box->GetScrollOffset() < 300.f && Tabs->GetSelectedIndex() == 1);
	Page.A1->SetShowAsSubTab(false);
	Box->RefreshSections();
	TestEqual(TEXT("Turned off, the sub-tab goes"), Tabs->GetOptionCount(), 4);

	// Tabs placed by hand stay as they are.
	UPrismTabBar* OwnTabs = Page.Host->WidgetTree->ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	OwnTabs->AddTab(FText::FromString(TEXT("One")));
	OwnTabs->AddTab(FText::FromString(TEXT("Two")));
	OwnTabs->SetLinkedScrollBox(Box);
	TestTrue(TEXT("A tab bar with its own tabs keeps them"), !OwnTabs->HasTabsFromSections() && OwnTabs->GetOptionCount() == 2);

	// Unlinked, scrolling no longer moves the selection.
	Tabs->SetLinkedScrollBox(nullptr);
	Page.ScrollTo(700.f);
	TestEqual(TEXT("Unlinked: the selection stays"), Tabs->GetSelectedIndex(), 0);

	Box->ReleaseSlateResources(true);
	return true;
}

#endif
