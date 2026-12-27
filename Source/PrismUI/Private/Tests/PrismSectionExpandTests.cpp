#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/NamedSlot.h"
#include "Components/OverlaySlot.h"
#include "Core/PrismSounds.h"
#include "Framework/Application/SlateApplication.h"
#include "Groups/CommonButtonGroupBase.h"
#include "Layout/ArrangedChildren.h"
#include "Slate/SPrismReveal.h"
#include "Tests/PrismSectionTestCommon.h"
#include "Tests/PrismSectionTestListener.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismSectionParts.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismTabBar.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSectionExpandTestsPrivate
{
	float GetHeight(SWidget& Widget)
	{
		Widget.SlatePrepass(1.f);
		return static_cast<float>(Widget.GetDesiredSize().Y);
	}

	float GetHeight(UWidget& Widget)
	{
		return GetHeight(Widget.TakeWidget().Get());
	}

	/** The one child as laid out in a widget as tall as it asks to be, or none. */
	TOptional<FGeometry> ArrangeChild(const TSharedRef<SWidget>& Widget)
	{
		Widget->SlatePrepass(1.f);
		FArrangedChildren Children(EVisibility::Visible);
		Widget->ArrangeChildren(FGeometry::MakeRoot(FVector2f(300.f, static_cast<float>(Widget->GetDesiredSize().Y)), FSlateLayoutTransform()), Children);
		return Children.Num() == 1 ? TOptional<FGeometry>(Children[0].Geometry) : TOptional<FGeometry>();
	}

	void Click(const UPrismSection& Section)
	{
		Section.GetToggle()->OnClicked().Broadcast();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRevealTest, "PrismUI.Widgets.Reveal", PrismTests::Flags)
bool FPrismRevealTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionExpandTestsPrivate;

	FPrismResolvedTransition Linear;
	Linear.Duration = 1.f;

	const TSharedRef<SPrismReveal> Reveal = SNew(SPrismReveal);
	Reveal->SetContent(SNew(SBox).WidthOverride(100.f).HeightOverride(188.f));
	Reveal->SetContentPadding(FMargin(0.f, 12.f, 0.f, 0.f));
	TestEqual(TEXT("Open, it is as tall as its content and the space around it"), GetHeight(*Reveal), 200.f, 0.01f);

	Reveal->SetOpen(false, Linear);
	TestTrue(TEXT("Closing starts from open"), Reveal->IsAnimating() && Reveal->GetAmount() == 1.f);
	Reveal->AdvanceTime(0.5f);
	const float Amount = Reveal->GetAmount();
	TestTrue(TEXT("On the way it is between"), Amount > 0.05f && Amount < 0.95f);
	TestEqual(TEXT("...and asks for that share of the height"), GetHeight(*Reveal), 200.f * Amount, 0.01f);
	TestEqual(TEXT("...but for the whole width"), static_cast<float>(Reveal->GetDesiredSize().X), 100.f, 0.01f);
	const TOptional<FGeometry> Part = ArrangeChild(Reveal);
	TestTrue(TEXT("The content keeps its own height and place, cut and not squeezed"), Part.IsSet()
		&& FMath::IsNearlyEqual(Part->GetLocalSize().Y, 188.f, 0.01f) && FMath::IsNearlyEqual(Part->GetLocalPositionAtCoordinates(FVector2f::ZeroVector).Y, 12.f, 0.01f));

	Reveal->SetOpen(true, Linear);
	TestEqual(TEXT("Opened again on the way, it goes on from there"), Reveal->GetAmount(), Amount);
	Reveal->AdvanceTime(1.f);
	TestTrue(TEXT("...to the end"), !Reveal->IsAnimating() && Reveal->GetAmount() == 1.f);

	Reveal->SetOpen(false);
	TestTrue(TEXT("Without a transition it closes at once"), !Reveal->IsAnimating() && Reveal->GetAmount() == 0.f);
	TestEqual(TEXT("...and takes no height, the space around the content included"), GetHeight(*Reveal), 0.f, 0.01f);
	TestEqual(TEXT("...but keeps its width"), static_cast<float>(Reveal->GetDesiredSize().X), 100.f, 0.01f);
	TestFalse(TEXT("...and its content is not laid out, so nothing in it takes a click or the focus"), ArrangeChild(Reveal).IsSet());

	Reveal->SetOpen(true, Linear);
	Reveal->AdvanceTime(0.5f);
	Reveal->SetOpen(true);
	TestTrue(TEXT("Asked to be open at once while opening, it is"), !Reveal->IsAnimating() && Reveal->GetAmount() == 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSectionExpandTest, "PrismUI.Widgets.SectionExpand", PrismTests::Flags)
bool FPrismSectionExpandTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;
	using namespace PrismSectionExpandTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the section in"), World))
	{
		return false;
	}
	UPrismSection* Section = CreateWidget<UPrismSection>(World, UPrismSection::StaticClass());
	Section->SetContentForSlot(UPrismSection::ContentSlotName, MakeGap(*Section->WidgetTree, 100.f));
	Section->SetTitle(INVTEXT("Audio"));
	const float PlainHeight = GetHeight(*Section);
	if (!TestTrue(TEXT("The ready layout has a toggle, an arrow and a reveal"), Section->GetToggle() && Section->GetArrow() && Section->GetContentReveal()))
	{
		return false;
	}
	TestTrue(TEXT("A section is not collapsible by default: no toggle, no arrow"), !Section->IsCollapsible()
		&& Section->GetToggle()->GetVisibility() == ESlateVisibility::Collapsed && Section->GetArrow()->GetVisibility() == ESlateVisibility::Collapsed);
	Section->SetExpanded(false);
	TestTrue(TEXT("...and shows its content whatever Expanded says"), Section->IsContentShown() && Section->GetContentReveal()->IsOpen());
	Section->SetExpanded(true);

	UPrismSectionTestListener* Listener = NewObject<UPrismSectionTestListener>();
	Section->OnExpandedChanged.AddDynamic(Listener, &UPrismSectionTestListener::HandleExpandedChanged);
	Section->SetCollapsible(true);
	TestTrue(TEXT("Collapsible: the toggle takes clicks and the arrow says open"), Section->GetToggle()->GetVisibility() == ESlateVisibility::Visible
		&& Section->GetArrow()->GetVisibility() == ESlateVisibility::HitTestInvisible && Section->GetArrow()->HasState(EPrismWidgetState::Selected));
	TestEqual(TEXT("...and the open section is as tall as one that does not close"), GetHeight(*Section), PlainHeight, 0.01f);

	const FPrismSectionLook& Look = Section->GetEffectiveLook();
	const UOverlaySlot* ToggleSlot = Cast<UOverlaySlot>(Section->GetToggle()->Slot);
	TestTrue(TEXT("The toggle reaches past the texts, which stay in place"), ToggleSlot && ToggleSlot->GetPadding() == FMargin(-8.f, -4.f, -8.f, -4.f) && Look.HeaderOutset == FMargin(8.f, 4.f));

	Click(*Section);
	TestTrue(TEXT("A click closes it, never on screen: at once"), !Section->IsExpanded() && !Section->IsContentShown() && !Section->GetContentReveal()->IsOpen() && !Section->GetContentReveal()->IsOpeningOrClosing());
	TestTrue(TEXT("...the arrow says closed"), !Section->GetArrow()->HasState(EPrismWidgetState::Selected));
	TestTrue(TEXT("...and it is reported once"), Listener->Take() == TArray<bool>({ false }));
	TestEqual(TEXT("...the content and the gap above it are gone"), GetHeight(*Section), PlainHeight - 100.f - Look.ContentSpacing, 0.01f);
	Section->SetExpanded(false);
	TestTrue(TEXT("Closing a closed one reports nothing"), Listener->Take().IsEmpty());
	Section->SynchronizeProperties();
	TestTrue(TEXT("It stays closed through a sync"), !Section->GetContentReveal()->IsOpen());

	Section->SetCollapsible(false);
	TestTrue(TEXT("No longer collapsible: a closed one shows its content"), Section->IsContentShown() && Section->GetContentReveal()->IsOpen());
	TestTrue(TEXT("...which is no change of Expanded"), Listener->Take().IsEmpty() && !Section->IsExpanded());
	Section->SetCollapsible(true);
	TestFalse(TEXT("...and collapsible again it is closed again"), Section->GetContentReveal()->IsOpen());

	TestTrue(TEXT("Open Now opens a closed one and says so"), Section->OpenNow() && Section->IsExpanded() && Section->GetContentReveal()->IsOpen());
	TestTrue(TEXT("...reported like any other change"), Listener->Take() == TArray<bool>({ true }));
	TestFalse(TEXT("...and has nothing to do on an open one"), Section->OpenNow());

	// The look reaches the parts, the sound included.
	FPrismSectionLook Quiet;
	Quiet.ToggleSound = NAME_None;
	Quiet.ArrowSpacing = 20.f;
	Quiet.HeaderOutset = FMargin(0.f);
	{
		PrismSounds::FScopedRecorder Recorder;
		CastChecked<UPrismButtonBase>(Section->GetToggle())->PlayClickSound();
		TestEqual(TEXT("The toggle sounds like a switch"), Recorder.Take(), FString(TEXT("Sound.Toggle")));
		Section->SetLook(Quiet);
		CastChecked<UPrismButtonBase>(Section->GetToggle())->PlayClickSound();
		TestEqual(TEXT("...or like nothing"), Recorder.Take(), FString());
	}
	TestTrue(TEXT("No outset: the toggle is as large as the texts"), ToggleSlot && ToggleSlot->GetPadding() == FMargin(0.f));

	// A design without a reveal: the content goes at once, and comes back.
	UPrismSection* Bare = CreateWidget<UPrismSection>(World, UPrismSection::StaticClass());
	UNamedSlot* BareSlot = Bare->GetContentSlot();
	BareSlot->RemoveFromParent();
	Cast<UVerticalBox>(Bare->WidgetTree->FindWidget(TEXT("Column")))->AddChildToVerticalBox(BareSlot);
	FObjectPropertyBase* RevealProperty = CastFieldChecked<FObjectPropertyBase>(UPrismSection::StaticClass()->FindPropertyByName(TEXT("ContentReveal")));
	RevealProperty->SetObjectPropertyValue_InContainer(Bare, nullptr);
	Bare->SetTitle(INVTEXT("Audio"));
	TestEqual(TEXT("A Content slot in a Vertical Box has the gap on its own slot"), TopPadding(BareSlot), Bare->GetEffectiveLook().ContentSpacing);
	Bare->SetCollapsible(true);
	TestTrue(TEXT("Open, the content is left as the design has it"), BareSlot->GetVisibility() != ESlateVisibility::Collapsed);
	Bare->SetExpanded(false);
	TestTrue(TEXT("Closed, it is hidden"), BareSlot->GetVisibility() == ESlateVisibility::Collapsed);
	Bare->SetExpanded(true);
	TestTrue(TEXT("Open again, it shows"), BareSlot->GetVisibility() == ESlateVisibility::SelfHitTestInvisible);

	Section->ReleaseSlateResources(true);
	Bare->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollToClosedSectionTest, "PrismUI.Widgets.ScrollToClosedSection", PrismTests::Flags)
bool FPrismScrollToClosedSectionTest::RunTest(const FString& Parameters)
{
	using namespace PrismSectionTestsPrivate;
	using namespace PrismSectionExpandTestsPrivate;

	UWorld* World = FindAnyWorld();
	FPage Page;
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !TestTrue(TEXT("The page is built"), Page.Build(*World)))
	{
		return false;
	}
	UPrismScrollBox* Box = Page.Box;
	UPrismTabBar* Tabs = Page.Host->WidgetTree->ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	Tabs->TakeWidget();
	Tabs->SetLinkedScrollBox(Box);
	for (UPrismSection* Section : { Page.A, Page.B, Page.C })
	{
		Section->SetTitle(FText::FromString(Section->GetName()));
		Section->SetCollapsible(true);
	}
	Page.Tick();
	const float OpenEnd = Box->GetScrollOffsetOfEnd();

	// Closed sections keep their place, in the list and among the tabs.
	Page.A->SetExpanded(false);
	Page.C->SetExpanded(false);
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("The content is shorter"), Box->GetScrollOffsetOfEnd() < OpenEnd - 600.f);
	TestTrue(TEXT("Closed sections are still sections, the ones inside them too"), Box->GetSections(true).Num() == 6 && Tabs->GetOptionCount() == 4);
	TestTrue(TEXT("At the top, closed A is read; what is inside it cannot be"), Box->GetActiveSection() == Page.A);

	// Scrolling to a closed section opens it, and arrives where it is with its content there.
	Box->ScrollToSection(Page.C, /*bAnimate*/ false);
	TestTrue(TEXT("Asked for, C opens at once"), Page.C->IsExpanded() && !Page.C->GetContentReveal()->IsOpeningOrClosing());
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("...and is the one read"), Box->GetActiveSection() == Page.C);
	TestTrue(TEXT("...the others stay as they were"), !Page.A->IsExpanded() && Page.B->IsExpanded());

	// A section inside a closed one.
	Box->ScrollToSection(Page.A2, /*bAnimate*/ false);
	TestTrue(TEXT("Asked for A2, its parent opens"), Page.A->IsExpanded());
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("...and A2 is read"), Box->GetActiveSection() == Page.A2 && Page.A->IsSectionActive());

	// The player closes the section being read; its tab is selected already, and a click on it opens the section.
	Box->ScrollToSection(Page.B, /*bAnimate*/ false);
	Page.Tick();
	Click(*Page.B);
	Page.Tick();
	Page.Tick();
	TestTrue(TEXT("Closed by the player, B stays closed while it is read"), Box->GetActiveSection() == Page.B && !Page.B->IsExpanded() && Tabs->GetSelectedIndex() == 1);
	UCommonButtonBase* TabB = Cast<UCommonButtonBase>(Tabs->GetChildAt(1));
	if (TestNotNull(TEXT("B's tab"), TabB))
	{
		Tabs->GetButtonGroup()->NativeOnButtonBaseClicked.Broadcast(TabB, 1);
		TestTrue(TEXT("A click on its tab opens it"), Page.B->IsExpanded());
		Page.Tick();
		TestTrue(TEXT("...with its tab still selected"), Tabs->GetSelectedIndex() == 1 && Box->GetActiveSection() == Page.B);
		Page.Tick();
	}

	// Another tab, of a closed section.
	Page.A->SetExpanded(false);
	Page.Tick();
	Page.Tick();
	Tabs->SetSelectedIndex(0);
	TestTrue(TEXT("Choosing the tab of a closed section opens it"), Page.A->IsExpanded());

	// Scrolling by hand opens nothing.
	Page.C->SetExpanded(false);
	Page.Tick();
	Page.ScrollTo(Box->GetScrollOffsetOfEnd());
	Page.Tick();
	TestFalse(TEXT("Reading past a closed section leaves it closed"), Page.C->IsExpanded());

	// At the end, a section closes: the view moves back with the end, and the wheel starts from there. The engine keeps
	// the old offset, so its first turns would go to catching up.
	Page.B->SetExpanded(false);
	Page.Tick();
	Page.Tick();
	const float ShorterEnd = Box->GetScrollOffsetOfEnd();
	TestTrue(TEXT("The offset kept is past the new end"), ShorterEnd > 100.f && Box->GetScrollOffset() > ShorterEnd + 100.f);
	const FGeometry ViewGeometry = FGeometry::MakeRoot(FVector2f(100.f, 200.f), FSlateLayoutTransform());
	const FPointerEvent WheelUp(0u, FSlateApplication::CursorPointerIndex, FVector2f::ZeroVector, FVector2f::ZeroVector, TSet<FKey>(), EKeys::MouseWheelAxis, 1.f, FModifierKeysState());
	Page.Slate->OnMouseWheel(ViewGeometry, WheelUp);
	TestTrue(FString::Printf(TEXT("One turn of the wheel moves the content (%.0f, end %.0f)"), Box->GetScrollOffset(), ShorterEnd), Box->GetScrollOffset() < ShorterEnd - 1.f);

	Tabs->SetLinkedScrollBox(nullptr);
	Box->ReleaseSlateResources(true);
	return true;
}

#endif
