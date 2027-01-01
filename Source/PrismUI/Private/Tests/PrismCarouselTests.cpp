// The rules of a Prism Carousel without a window: where the strip stands, which page is in front and what it reports.

#include "Components/TextBlock.h"
#include "Core/PrismSounds.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Slate/SPrismCarousel.h"
#include "Slate/SPrismCarouselPages.h"
#include "Slate/SPrismCarouselParts.h"
#include "Tests/PrismCarouselTestTypes.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/PrismCarousel.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismCarouselTestsPrivate
{
	constexpr float Tolerance = 0.001f;
	constexpr float Seconds = 5.f;

	FPrismResolvedTransition MakeSlide()
	{
		FPrismResolvedTransition Slide;
		Slide.Duration = 1.f;
		Slide.Curve = FPrismEasingCurve(EPrismEasing::Linear);
		return Slide;
	}

	TSharedRef<SPrismCarouselPages> MakePages(int32 Num, bool bWrap)
	{
		TSharedRef<SPrismCarouselPages> Pages = SNew(SPrismCarouselPages);
		FPrismCarouselLayout Layout;
		Layout.bWrap = bWrap;
		Pages->SetLayout(Layout);
		for (int32 Index = 0; Index < Num; ++Index)
		{
			Pages->InsertPage(SNew(SSpacer).Size(FVector2D(100.0 + Index, 50.0)), Index);
		}
		return Pages;
	}

	/** A carousel with pages and a listener that hears it. */
	struct FCarousel
	{
		explicit FCarousel(int32 NumPages)
			: Widget(NewObject<UPrismCarousel>(GetTransientPackage()))
			, Listener(NewObject<UPrismCarouselTestListener>(GetTransientPackage()))
		{
			for (int32 Index = 0; Index < NumPages; ++Index)
			{
				Widget->AddChild(NewObject<UTextBlock>(Widget.Get()));
			}
			Widget->OnPageChanged.AddDynamic(Listener.Get(), &UPrismCarouselTestListener::HandlePageChanged);
			Listener->Take();
			Slate = Widget->TakeWidget();
		}

		~FCarousel() { Widget->ReleaseSlateResources(true); }

		const SPrismCarousel& GetSlate() const { return *Widget->GetSlateCarousel(); }
		void Advance(float Time) const { Widget->GetSlateCarousel()->AdvanceTime(Time); }

		TStrongObjectPtr<UPrismCarousel> Widget;
		TStrongObjectPtr<UPrismCarouselTestListener> Listener;
		TSharedPtr<SWidget> Slate;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselStripTest, "PrismUI.Carousel.Strip", PrismTests::Flags)

bool FPrismCarouselStripTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselTestsPrivate;
	const FPrismResolvedTransition Slide = MakeSlide();

	const TSharedRef<SPrismCarouselPages> Row = MakePages(4, /*bWrap*/ false);
	Row->SlatePrepass(1.f);
	TestEqual(TEXT("It asks for the size of its largest page"), FVector2D(Row->GetDesiredSize()), FVector2D(103.0, 50.0));

	Row->SetActivePage(1, 0, Slide);
	Row->Advance(0.5f);
	TestEqual(TEXT("Half way, the strip stands between two pages"), Row->GetPosition(), 0.5f, Tolerance);
	Row->SetActivePage(2, 0, Slide);
	TestEqual(TEXT("A turn during another one starts where the strip is"), Row->GetPosition(), 0.5f, Tolerance);
	Row->Advance(0.5f);
	TestEqual(TEXT("... and goes to the newest page"), Row->GetPosition(), 1.25f, Tolerance);
	Row->SetActivePage(1, 0, Slide);
	Row->Advance(2.f);
	TestEqual(TEXT("Turning back during a move works too"), Row->GetPosition(), 1.f, Tolerance);
	TestFalse(TEXT("It rests at the end"), Row->IsMoving());

	Row->SetActivePage(3);
	TestEqual(TEXT("An instant turn is there at once"), Row->GetPosition(), 3.f, Tolerance);
	Row->SetActivePage(0, 0, Slide);
	Row->Advance(0.5f);
	TestEqual(TEXT("Without wrapping, last to first goes back over the pages between"), Row->GetPosition(), 1.5f, Tolerance);

	const TSharedRef<SPrismCarouselPages> Ring = MakePages(4, /*bWrap*/ true);
	Ring->SetActivePage(3, -1, Slide);
	Ring->Advance(0.5f);
	TestEqual(TEXT("With wrapping, first to last is one step back"), Ring->GetPosition(), -0.5f, Tolerance);
	TestEqual(TEXT("... where the last page waits on the left"), SPrismCarouselPages::GetOffset(3, Ring->GetPosition(), 4, true), -0.5f, Tolerance);
	Ring->SetActivePage(2, -1, Slide);
	Ring->Advance(2.f);
	TestEqual(TEXT("Two quick steps back are two pages"), Ring->GetPosition(), 2.f, Tolerance);
	Ring->SetActivePage(3);
	Ring->SetActivePage(0, 0, Slide);
	Ring->Advance(0.5f);
	TestEqual(TEXT("A page asked for by number takes the shorter way"), Ring->GetPosition(), 3.5f, Tolerance);

	const TSharedRef<SPrismCarouselPages> Pair = MakePages(2, /*bWrap*/ true);
	Pair->SetActivePage(1, -1, Slide);
	Pair->Advance(0.5f);
	TestEqual(TEXT("With two pages the direction asked for is kept"), Pair->GetPosition(), -0.5f, Tolerance);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselPagesTest, "PrismUI.Carousel.Pages", PrismTests::Flags)

bool FPrismCarouselPagesTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselTestsPrivate;
	PrismSounds::FScopedRecorder Sounds;
	FCarousel Carousel(3);
	UPrismCarousel& Widget = *Carousel.Widget;
	UPrismCarouselTestListener& Listener = *Carousel.Listener;
	const auto TookPages = [this, &Listener](const TCHAR* What, const TArray<int32>& Wanted)
	{
		const auto ToText = [](int32 Page) { return FString::FromInt(Page); };
		TestEqual(What, FString::JoinBy(Listener.Take(), TEXT(","), ToText), FString::JoinBy(Wanted, TEXT(","), ToText));
	};

	TestEqual(TEXT("Every child is a page"), Widget.GetNumPages(), 3);
	TestEqual(TEXT("It starts on the first page"), Widget.GetActivePage(), 0);
	TookPages(TEXT("The page it starts with is no news"), {});

	Widget.PreviousPage();
	TestEqual(TEXT("There is nothing before the first page"), Widget.GetActivePage(), 0);
	TestEqual(TEXT("... and nothing is heard"), Sounds.Take(), FString());
	Widget.NextPage();
	Widget.NextPage();
	Widget.NextPage();
	TestEqual(TEXT("Next Page goes forward and ends at the last"), Widget.GetActivePage(), 2);
	TestEqual(TEXT("Each turn of the player is heard"), Sounds.Take(), FString(TEXT("Sound.Tick, Sound.Tick")));
	TookPages(TEXT("Each page is reported once"), { 1, 2 });

	Widget.SetWrap(true);
	Widget.NextPage();
	TestEqual(TEXT("With Wrap the first page follows the last"), Widget.GetActivePage(), 0);
	Widget.PreviousPage();
	TestEqual(TEXT("... and the other way round"), Widget.GetActivePage(), 2);
	Listener.Take();
	Sounds.Take();

	Widget.SetActivePage(1);
	Widget.SetActivePage(1);
	TookPages(TEXT("Set Active Page reports a change, not a repeat"), { 1 });
	TestEqual(TEXT("... and is not heard: the player did nothing"), Sounds.Take(), FString());
	Widget.SetActivePage(99);
	TestEqual(TEXT("A number past the end is the last page"), Widget.GetActivePage(), 2);
	Listener.Take();

	UWidget* InFront = Widget.GetActivePageWidget();
	UWidget* First = Widget.GetChildAt(0);
	Widget.RemoveChild(First);
	TestTrue(TEXT("The page in front stays when one before it goes"), Widget.GetActivePageWidget() == InFront);
	TestEqual(TEXT("... with a new number"), Widget.GetActivePage(), 1);
	TestEqual(TEXT("... which the strip stands at"), Carousel.GetSlate().GetPages()->GetPosition(), 1.f, Tolerance);
	TookPages(TEXT("... and that is reported"), { 1 });
	Widget.RemoveChild(InFront);
	TestEqual(TEXT("When the last page in front goes, the one before it comes"), Widget.GetActivePage(), 0);
	Widget.ClearChildren();
	TestEqual(TEXT("Without pages there is none in front"), Widget.GetActivePage(), -1);
	TestFalse(TEXT("... and nothing to focus"), Carousel.GetSlate().SupportsKeyboardFocus());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselItemsTest, "PrismUI.Carousel.Items", PrismTests::Flags)

bool FPrismCarouselItemsTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselTestsPrivate;
	UWorld* World = nullptr;
	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		World = World ? World : Context.World();
	}
	if (!TestNotNull(TEXT("A world"), World))
	{
		return false;
	}
	TStrongObjectPtr<UPrismCarousel> Widget(NewObject<UPrismCarousel>(World));
	TStrongObjectPtr<UPrismCarouselTestListener> Listener(NewObject<UPrismCarouselTestListener>(GetTransientPackage()));
	Widget->AddChild(NewObject<UTextBlock>(Widget.Get()));
	const TSharedRef<SWidget> Slate = Widget->TakeWidget();
	Widget->OnPageChanged.AddDynamic(Listener.Get(), &UPrismCarouselTestListener::HandlePageChanged);

	TArray<UObject*> Items;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Items.Add(NewObject<UPrismCarouselTestListener>(GetTransientPackage()));
	}
	AddExpectedMessagePlain(TEXT("Result=NoEntryClass"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Widget->SetItems(Items);
	TestEqual(TEXT("Without an Entry Class no pages are made"), Widget->GetNumPages(), 1);

	Widget->SetEntryClass(UPrismCarouselTestCard::StaticClass());
	Widget->SetItems(Items);
	TestEqual(TEXT("A page for each item, after the one placed by hand"), Widget->GetNumPages(), 4);
	for (int32 Index = 0; Index < Items.Num(); ++Index)
	{
		const UPrismCarouselTestCard* Card = Cast<UPrismCarouselTestCard>(Widget->GetChildAt(Index + 1));
		TestTrue(*FString::Printf(TEXT("Page %d got its item"), Index + 1), Card && Card->Item == Items[Index]);
	}
	TestEqual(TEXT("The page in front stays"), Widget->GetActivePage(), 0);
	TestEqual(TEXT("... so nothing is reported"), Listener->Take().Num(), 0);

	Widget->SetActivePage(3);
	Listener->Take();
	Items.Pop();
	Widget->SetItems(Items);
	TestEqual(TEXT("A new list replaces the pages of the old one"), Widget->GetNumPages(), 3);
	TestEqual(TEXT("... and the nearest page comes to the front"), Widget->GetActivePage(), 2);
	TestEqual(TEXT("... reported once, as one change"), Listener->Take().Num(), 1);
	Widget->SetItems({});
	TestEqual(TEXT("An empty list leaves the page placed by hand"), Widget->GetNumPages(), 1);
	Widget->ReleaseSlateResources(true);

	TStrongObjectPtr<UPrismCarousel> Later(NewObject<UPrismCarousel>(World));
	Later->SetEntryClass(UPrismCarouselTestCard::StaticClass());
	Later->SetActivePage(2);
	Later->SetItems({ Items[0], Items[1], Items[0], Items[1] });
	TestEqual(TEXT("A page chosen before its item came is in front once it is there"), Later->GetActivePage(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCarouselAutoAdvanceTest, "PrismUI.Carousel.AutoAdvance", PrismTests::Flags)

bool FPrismCarouselAutoAdvanceTest::RunTest(const FString& Parameters)
{
	using namespace PrismCarouselTestsPrivate;
	FCarousel Carousel(3);
	UPrismCarousel& Widget = *Carousel.Widget;
	Carousel.Advance(Seconds * 10.f);
	TestEqual(TEXT("Off unless asked for"), Widget.GetActivePage(), 0);
	TestFalse(TEXT("... and its dots show no time"), Carousel.GetSlate().GetDots()->GetProgress().IsSet());

	Widget.SetAutoAdvance(Seconds);
	TestTrue(TEXT("On with seconds"), Widget.IsAutoAdvancing());
	Carousel.Advance(Seconds * 0.5f);
	TestEqual(TEXT("The dot shows the time that is over"), Carousel.GetSlate().GetDots()->GetProgress().Get(-1.f), 0.5f, Tolerance);
	TestEqual(TEXT("The page stays its time"), Widget.GetActivePage(), 0);
	Carousel.Advance(Seconds * 0.6f);
	TestEqual(TEXT("... and the next one comes"), Widget.GetActivePage(), 1);
	TestEqual(TEXT("... with its whole time"), Carousel.GetSlate().GetDots()->GetProgress().Get(-1.f), 0.f, Tolerance);
	Carousel.Advance(Seconds);
	Carousel.Advance(Seconds);
	TestEqual(TEXT("After the last comes the first, also without Wrap"), Widget.GetActivePage(), 0);

	Widget.SetActivePage(1);
	TestTrue(TEXT("The game's own turn does not stop it"), Widget.IsAutoAdvancing());
	Widget.NextPage();
	TestFalse(TEXT("The player's turn stops it"), Widget.IsAutoAdvancing());
	Carousel.Advance(Seconds * 10.f);
	TestEqual(TEXT("... for good"), Widget.GetActivePage(), 2);
	TestFalse(TEXT("... and the dots show no time"), Carousel.GetSlate().GetDots()->GetProgress().IsSet());
	Widget.SetAutoAdvance(Seconds);
	TestTrue(TEXT("Setting the seconds starts it again"), Widget.IsAutoAdvancing());

	Widget.ClearChildren();
	TestFalse(TEXT("Nothing to turn without pages"), Widget.IsAutoAdvancing());
	return true;
}

#endif
