#include "Core/PrismNotification.h"
#include "Core/PrismNotificationLibrary.h"
#include "Core/PrismNotificationSubsystem.h"
#include "Core/PrismSounds.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestToast.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/PrismToast.h"
#include "Widgets/PrismToastHost.h"
#include "Widgets/SVirtualWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Lets the tests move the subsystem's time by hand. */
struct FPrismNotificationTestAccess
{
	static bool Update(UPrismNotificationSubsystem& Notifications, float DeltaSeconds) { return Notifications.Update(DeltaSeconds); }
	static bool IsAwake(const UPrismNotificationSubsystem& Notifications) { return Notifications.Ticker.IsValid(); }
};

namespace PrismNotificationTestsPrivate
{
	UWorld* FindAnyWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Context : GEngine->GetWorldContexts())
			{
				if (Context.World())
				{
					return Context.World();
				}
			}
		}
		return nullptr;
	}

	FPrismNotification Make(const TCHAR* Id, float Duration = 0.f, int32 Priority = 0)
	{
		FPrismNotification Notification;
		Notification.Id = Id;
		Notification.Title = FText::FromString(Id);
		Notification.Duration = Duration;
		Notification.Priority = Priority;
		return Notification;
	}

	/** The Ids shown after DeltaSeconds, as "A B C". Two places, two seconds each. */
	FString Advance(FPrismNotificationQueue& Queue, float DeltaSeconds, int32 MaxShown = 2)
	{
		return FString::JoinBy(Queue.Advance(DeltaSeconds, MaxShown, 2.f), TEXT(" "), [](const FPrismNotificationQueue::FEntry& Entry) { return Entry.Notification.Id.ToString(); });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNotificationQueueTest, "PrismUI.Notification.Queue", PrismTests::Flags)

bool FPrismNotificationQueueTest::RunTest(const FString& Parameters)
{
	using namespace PrismNotificationTestsPrivate;

	FPrismNotificationQueue Queue;
	TestEqual(TEXT("Nothing is shown from an empty queue"), Advance(Queue, 1.f), FString());

	Queue.Add(Make(TEXT("A")));
	Queue.Add(Make(TEXT("B"), 5.f));
	Queue.Add(Make(TEXT("C")));
	TestEqual(TEXT("As many as there is room for, in the order they came"), Advance(Queue, 10.f), FString(TEXT("A B")));
	TestEqual(TEXT("...their time starts when they appear"), Queue.Find(TEXT("A"))->TimeLeft, 2.f);
	TestEqual(TEXT("...with a time of their own when they have one"), Queue.Find(TEXT("B"))->TimeLeft, 5.f);
	Advance(Queue, 1.5f);
	TestEqual(TEXT("The share of time left"), Queue.Find(TEXT("A"))->GetTimeLeftShare(), 0.25f);
	TestFalse(TEXT("One that waits is not shown"), Queue.Find(TEXT("C"))->bShown);
	TestEqual(TEXT("When one's time is over, the next takes its place"), Advance(Queue, 0.5f), FString(TEXT("B C")));
	TestEqual(TEXT("...with its whole time: none passed while it waited"), Queue.Find(TEXT("C"))->TimeLeft, 2.f);
	TestNull(TEXT("...and the first is gone"), Queue.Find(TEXT("A")));

	FPrismNotification Stays = Make(TEXT("Stays"));
	Stays.bUntilRemoved = true;
	Queue.Reset();
	Queue.Add(Stays);
	Advance(Queue, 0.f);
	TestEqual(TEXT("One that stays until removed outlives any time"), Advance(Queue, 1000.f), FString(TEXT("Stays")));
	TestTrue(TEXT("...and has no time to show"), Queue.Find(TEXT("Stays"))->GetTimeLeftShare() < 0.f);
	TestTrue(TEXT("It can be removed"), Queue.Remove(TEXT("Stays")));
	TestFalse(TEXT("...once"), Queue.Remove(TEXT("Stays")));
	TestEqual(TEXT("...and is no longer shown"), Advance(Queue, 0.f), FString());

	const FName First = Queue.Add(Make(TEXT("")));
	const FName Second = Queue.Add(Make(TEXT("")));
	TestTrue(TEXT("Without an Id each gets one of its own"), !First.IsNone() && !Second.IsNone() && First != Second && Queue.Num() == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNotificationUpdateTest, "PrismUI.Notification.SameId", PrismTests::Flags)

bool FPrismNotificationUpdateTest::RunTest(const FString& Parameters)
{
	using namespace PrismNotificationTestsPrivate;

	FPrismNotificationQueue Queue;
	Queue.Add(Make(TEXT("Download")));
	Queue.Add(Make(TEXT("Other")));
	const FPrismNotificationQueue::FShown Shown = Queue.Advance(0.f, 2, 2.f);
	TestTrue(TEXT("The first time it is shown its sound is due"), Shown.Num() == 2 && Shown[0].bSoundDue);
	TestFalse(TEXT("...and only then"), Queue.Advance(1.5f, 2, 2.f)[0].bSoundDue);

	FPrismNotification Changed = Make(TEXT("Download"));
	Changed.Title = FText::FromString(TEXT("40%"));
	TestEqual(TEXT("The same Id comes back"), Queue.Add(Changed), FName(TEXT("Download")));
	TestEqual(TEXT("...without a second notification"), Queue.Num(), 2);
	TestEqual(TEXT("...with the new text"), Queue.Find(TEXT("Download"))->Notification.Title.ToString(), FString(TEXT("40%")));
	TestTrue(TEXT("...which whoever shows it can tell"), Queue.Find(TEXT("Download"))->Revision > 0);
	TestFalse(TEXT("...and without a sound"), Queue.Find(TEXT("Download"))->bSoundDue);
	TestEqual(TEXT("Its time starts again, so the other one ends first"), Advance(Queue, 0.5f), FString(TEXT("Download")));
	TestEqual(TEXT("...from the whole"), Queue.Find(TEXT("Download"))->TimeLeft, 2.f);

	Changed.Kind = EPrismNotificationKind::Success;
	Queue.Add(Changed);
	TestTrue(TEXT("Becoming another kind is heard"), Queue.Find(TEXT("Download"))->bSoundDue);

	Changed.bUntilRemoved = true;
	Queue.Add(Changed);
	Advance(Queue, 0.f);
	Advance(Queue, 100.f);
	Changed.bUntilRemoved = false;
	Queue.Add(Changed);
	Advance(Queue, 1.f);
	TestEqual(TEXT("One that stayed starts its time when it is changed to have one"), Queue.Find(TEXT("Download"))->TimeLeft, 2.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNotificationPriorityTest, "PrismUI.Notification.Priority", PrismTests::Flags)

bool FPrismNotificationPriorityTest::RunTest(const FString& Parameters)
{
	using namespace PrismNotificationTestsPrivate;

	FPrismNotificationQueue Queue;
	Queue.Add(Make(TEXT("A")));
	Queue.Add(Make(TEXT("B")));
	Queue.Add(Make(TEXT("C")));
	Queue.Add(Make(TEXT("Soon"), 0.f, 1));
	TestEqual(TEXT("A higher one is shown first"), Advance(Queue, 0.f), FString(TEXT("Soon A")));
	Advance(Queue, 1.5f);

	Queue.Add(Make(TEXT("Urgent"), 0.f, 2));
	TestEqual(TEXT("One above all takes the place of the lowest"), Advance(Queue, 0.f), FString(TEXT("Urgent Soon")));
	TestEqual(TEXT("When there is room the one that gave way comes back, before those that never had a turn"), Advance(Queue, 0.5f), FString(TEXT("Urgent A")));
	TestEqual(TEXT("...with its whole time"), Queue.Find(TEXT("A"))->TimeLeft, 2.f);

	TestEqual(TEXT("With less room the lowest waits"), Advance(Queue, 0.f, /*MaxShown*/ 1), FString(TEXT("Urgent")));
	Queue.Add(Make(TEXT("C"), 0.f, 3));
	TestEqual(TEXT("A change of priority moves one that waits"), Advance(Queue, 0.f), FString(TEXT("C Urgent")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNotificationHostsTest, "PrismUI.Notification.Hosts", PrismTests::Flags)

bool FPrismNotificationHostsTest::RunTest(const FString& Parameters)
{
	using namespace PrismNotificationTestsPrivate;
	using FAccess = FPrismNotificationTestAccess;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create widgets in"), World))
	{
		return false;
	}
	PrismSounds::FScopedRecorder Sounds;
	TStrongObjectPtr<ULocalPlayer> Player(NewObject<ULocalPlayer>(GEngine));
	TStrongObjectPtr<UPrismNotificationSubsystem> Notifications(NewObject<UPrismNotificationSubsystem>(Player.Get()));

	TestNull(TEXT("Without a player there are no notifications"), UPrismNotificationSubsystem::Get(nullptr));
	TestFalse(TEXT("It sleeps while there is nothing to show"), FAccess::IsAwake(*Notifications));
	Notifications->Show(Make(TEXT("A"), 2.f));
	TestTrue(TEXT("...and wakes for a notification"), FAccess::IsAwake(*Notifications));
	TestTrue(TEXT("With no place to appear it waits"), FAccess::Update(*Notifications, 10.f) && Notifications->HasNotification(TEXT("A")) && !Notifications->GetCurrentHost());

	// A HUD with a host, and a menu page over it with another, in one window.
	TStrongObjectPtr<UPrismToastHost> Hud(CreateWidget<UPrismToastHost>(World, UPrismToastHost::StaticClass()));
	TStrongObjectPtr<UPrismToastHost> Menu(CreateWidget<UPrismToastHost>(World, UPrismToastHost::StaticClass()));
	TSharedPtr<SWidgetSwitcher> Pages;
	const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(800.0, 600.0));
	Window->SetContent(SNew(SBox)
	[
		SAssignNew(Pages, SWidgetSwitcher)
		+ SWidgetSwitcher::Slot()[Hud->TakeWidget()]
		+ SWidgetSwitcher::Slot()[Menu->TakeWidget()]
	]);
	Notifications->AddHost(*Hud);
	Notifications->AddHost(*Menu);

	TestTrue(TEXT("A host on the page that shows is on screen"), Hud->IsOnScreen());
	TestFalse(TEXT("...one on another page is not"), Menu->IsOnScreen());
	FAccess::Update(*Notifications, 0.f);
	TestTrue(TEXT("The notification appears in the one on screen"), Notifications->GetCurrentHost() == Hud.Get() && Hud->FindToast(TEXT("A")) && !Menu->HasToasts());
	TestEqual(TEXT("...with its sound"), Sounds.Take(), FString(TEXT("Sound.Notify")));
	FAccess::Update(*Notifications, 0.5f);

	Pages->SetActiveWidgetIndex(1);
	FAccess::Update(*Notifications, 0.5f);
	TestTrue(TEXT("On another page it moves to that page's host"), Notifications->GetCurrentHost() == Menu.Get() && Menu->FindToast(TEXT("A")) && !Hud->HasToasts());
	TestTrue(TEXT("...at once, without fading in again"), Menu->FindToast(TEXT("A")) && Menu->FindToast(TEXT("A"))->GetMotionProgress() == 1.f);
	TestEqual(TEXT("...and without a second sound"), Sounds.Take(), FString());

	Hud->SetVisibility(ESlateVisibility::Collapsed);
	Pages->SetActiveWidgetIndex(0);
	TestFalse(TEXT("A hidden host is not on screen"), Hud->IsOnScreen());
	TestTrue(TEXT("...and with no other place the notification waits"), FAccess::Update(*Notifications, 10.f) && Notifications->HasNotification(TEXT("A")) && !Menu->HasToasts());
	Hud->SetVisibility(ESlateVisibility::HitTestInvisible);
	FAccess::Update(*Notifications, 0.5f);
	TestNotNull(TEXT("...until there is one again"), Hud->FindToast(TEXT("A")));

	Notifications->Remove(TEXT("A"));
	TestFalse(TEXT("Removed: it is no longer there"), Notifications->HasNotification(TEXT("A")));
	TestTrue(TEXT("...and its toast goes on until it has faded out"), FAccess::Update(*Notifications, 0.f) && Hud->HasToasts() && !Hud->FindToast(TEXT("A")));

	Notifications->RemoveHost(*Hud);
	Notifications->RemoveHost(*Menu);
	TestFalse(TEXT("With nothing to show and no host it is done"), FAccess::Update(*Notifications, 0.f));
	Notifications->Deinitialize();
	TestFalse(TEXT("It leaves no timer behind"), FAccess::IsAwake(*Notifications));

	AddExpectedError(TEXT("Result=NoLocalPlayer"), EAutomationExpectedErrorFlags::Contains, 1);
	TestTrue(TEXT("The node without a player says so and shows nothing"), UPrismNotificationLibrary::ShowPrismNotification(World, FText::GetEmpty(), FText::GetEmpty(), EPrismNotificationKind::Info, NAME_None, NAME_None).IsNone());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNotificationReentryTest, "PrismUI.Notification.ToastGraph", PrismTests::Flags)

bool FPrismNotificationReentryTest::RunTest(const FString& Parameters)
{
	using namespace PrismNotificationTestsPrivate;
	using FAccess = FPrismNotificationTestAccess;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create widgets in"), World))
	{
		return false;
	}
	PrismSounds::FScopedRecorder Sounds;
	TStrongObjectPtr<ULocalPlayer> Player(NewObject<ULocalPlayer>(GEngine));
	TStrongObjectPtr<UPrismNotificationSubsystem> Notifications(NewObject<UPrismNotificationSubsystem>(Player.Get()));
	TStrongObjectPtr<UPrismToastHost> Host(CreateWidget<UPrismToastHost>(World, UPrismToastHost::StaticClass()));
	Host->SetToastClass(UPrismTestToast::StaticClass());
	const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(800.0, 600.0));
	Window->SetContent(Host->TakeWidget());
	Notifications->AddHost(*Host);

	// A toast's graph shows and removes others while the host is making it.
	int32 Added = 0;
	TGuardValue<TFunction<void()>> Guard(UPrismTestToast::OnConstructed, [&]()
	{
		while (Added < 20)
		{
			Notifications->Show(Make(*FString::Printf(TEXT("Added%d"), Added++)));
		}
		Notifications->Remove(TEXT("B"));
	});
	Notifications->Show(Make(TEXT("A")));
	Notifications->Show(Make(TEXT("B")));
	TestTrue(TEXT("A toast's graph can show others"), FAccess::Update(*Notifications, 0.f) && Added == 20 && Notifications->HasNotification(TEXT("Added19")));
	FAccess::Update(*Notifications, 0.f);
	TestTrue(TEXT("...which take their turn from the next frame"), Host->FindToast(TEXT("A")) && Host->FindToast(TEXT("Added0")) && !Host->FindToast(TEXT("B")));

	// ...or takes the host away.
	Notifications->RemoveAll();
	Host->Clear();
	UPrismTestToast::OnConstructed = [&Window]() { Window->SetContent(SNullWidget::NullWidget); };
	Notifications->Show(Make(TEXT("C")));
	Notifications->Show(Make(TEXT("D")));
	FAccess::Update(*Notifications, 0.f);
	TestTrue(TEXT("A toast's graph can take the host away"), !Host->HasToasts() && !Host->IsOnScreen() && Notifications->HasNotification(TEXT("C")));
	Notifications->Deinitialize();
	return true;
}

#endif
