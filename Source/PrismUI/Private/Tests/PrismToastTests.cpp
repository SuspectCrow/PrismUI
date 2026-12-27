#include "Core/PrismSounds.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Slate/SPrismReveal.h"
#include "Styles/PrismToastStyle.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismProgressBar.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismToast.h"
#include "Widgets/PrismToastHost.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismToastTestsPrivate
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

	FPrismNotification Make(const TCHAR* Id, EPrismNotificationKind Kind = EPrismNotificationKind::Info)
	{
		FPrismNotification Notification;
		Notification.Id = Id;
		Notification.Title = FText::FromString(Id);
		Notification.Kind = Kind;
		return Notification;
	}

	bool IsShown(const UWidget* Widget)
	{
		return Widget && Widget->GetVisibility() != ESlateVisibility::Collapsed;
	}

	/** The toasts' titles from top to bottom, as "A B C"; those on their way out in brackets. */
	FString Describe(const UPrismToastHost& Host)
	{
		return FString::JoinBy(Host.GetToasts(), TEXT(" "), [&Host](const UPrismToast* Toast)
		{
			const FString Id = Toast->GetNotification().Id.ToString();
			return Host.FindToast(Toast->GetNotification().Id) == Toast ? Id : FString::Printf(TEXT("(%s)"), *Id);
		});
	}

	/** What the subsystem does in a frame, without the reveals' own ticker. */
	void Update(UPrismToastHost& Host, FPrismNotificationQueue& Queue, float DeltaSeconds)
	{
		Host.ShowNotifications(Queue.Advance(DeltaSeconds, Host.GetMaxToasts(), 100.f), DeltaSeconds);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismToastLayoutTest, "PrismUI.Widgets.Toast.Layout", PrismTests::Flags)

bool FPrismToastLayoutTest::RunTest(const FString& Parameters)
{
	using namespace PrismToastTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create widgets in"), World))
	{
		return false;
	}
	TStrongObjectPtr<UPrismToast> Toast(CreateWidget<UPrismToast>(World, UPrismToast::StaticClass()));
	Toast->TakeWidget();
	TestTrue(TEXT("Its parts are there"), Toast->GetPanel() && Toast->GetStrip() && Toast->GetIconWidget() && Toast->GetTitleText() && Toast->GetBodyText() && Toast->GetTimeBar());
	TestTrue(TEXT("It takes no clicks"), Toast->GetVisibility() == ESlateVisibility::HitTestInvisible);
	TestFalse(TEXT("...and no focus"), Toast->IsFocusable());

	FPrismNotification Notification = Make(TEXT("Saved"), EPrismNotificationKind::Success);
	Toast->SetNotification(Notification);
	TestTrue(TEXT("It shows the title"), IsShown(Toast->GetTitleText()) && Toast->GetTitleText()->GetText().ToString() == TEXT("Saved"));
	TestFalse(TEXT("...and hides an empty body"), IsShown(Toast->GetBodyText()));
	TestFalse(TEXT("No icon for a kind without one"), IsShown(Toast->GetIconWidget()));
	TestEqual(TEXT("The strip has the kind's colour"), Toast->GetStrip()->GetAppearance().Fills[0].Color.Token, FName(TEXT("Success")));
	TestEqual(TEXT("...and so has the time bar"), Toast->GetTimeBar()->GetEffectiveLook().Fill.Fills[0].Color.Token, FName(TEXT("Success")));
	TestEqual(TEXT("...and its sound is the kind's"), Toast->GetSound(), FName(TEXT("Sound.Notify")));

	FPrismToastLook Look;
	Look.Error.Icon = TEXT("Kind.Icon");
	Look.StripWidth = 0.f;
	Look.PanelWidth = 420.f;
	Toast->SetLook(Look);
	Notification.Kind = EPrismNotificationKind::Error;
	Notification.Body = FText::FromString(TEXT("<Primary>Body</>"));
	Toast->SetNotification(Notification);
	TestTrue(TEXT("A kind's icon"), IsShown(Toast->GetIconWidget()) && Toast->GetIconWidget()->GetIcon() == FName(TEXT("Kind.Icon")));
	TestFalse(TEXT("No strip without a width"), IsShown(Toast->GetStrip()));
	TestEqual(TEXT("The panel's width"), Toast->GetPanel()->GetSizeConstraints().Width, 420.f);
	TestTrue(TEXT("The body shows"), IsShown(Toast->GetBodyText()));
	Notification.Icon = TEXT("Own.Icon");
	Toast->SetNotification(Notification);
	TestEqual(TEXT("Its own icon comes before the kind's"), Toast->GetIconWidget()->GetIcon(), FName(TEXT("Own.Icon")));

	Toast->SetTimeLeftShare(0.25f);
	TestEqual(TEXT("The bar shows the time left"), Toast->GetTimeBar()->GetPercent(), 0.25f);
	Toast->SetTimeLeftShare(-1.f);
	TestFalse(TEXT("...and hides when there is none to show"), IsShown(Toast->GetTimeBar()));
	Toast->SetTimeLeftShare(1.f);
	TestTrue(TEXT("...and is back when there is"), IsShown(Toast->GetTimeBar()) && Toast->GetTimeBar()->GetPercent() == 1.f);

	TStrongObjectPtr<UPrismToastStyle> Style(NewObject<UPrismToastStyle>());
	Style->Look.TimeBarThickness = 0.f;
	Toast->SetStyle(Style.Get());
	TestFalse(TEXT("A style asset takes the place of the look: a bar without thickness is hidden"), IsShown(Toast->GetTimeBar()));

	// The fade starts from nothing, slides from the edge, and ends exactly in place.
	Style->Look.SlideDistance = 24.f;
	Style->Look.Transition = FPrismTransition(NAME_None, 1.f, NAME_None);
	const FPrismResolvedTransition Motion = Toast->StartMotion(/*bIn*/ true, FVector2D(1.0, 0.0));
	TestEqual(TEXT("It says how long it takes"), Motion.Duration, 1.f);
	TestTrue(TEXT("It starts gone, a step from its place"), Toast->GetRenderOpacity() == 0.f && Toast->GetRenderTransform().Translation.X == 24.0);
	TestFalse(TEXT("...is on its way"), Toast->AdvanceMotion(0.5f));
	TestTrue(TEXT("...part shown"), Toast->GetRenderOpacity() > 0.f && Toast->GetRenderOpacity() < 1.f);
	TestTrue(TEXT("...and arrives"), Toast->AdvanceMotion(0.5f) && Toast->GetRenderOpacity() == 1.f && Toast->GetRenderTransform().Translation.X == 0.0);
	Toast->StartMotion(/*bIn*/ false, FVector2D(1.0, 0.0), /*bAnimate*/ false);
	TestEqual(TEXT("Without animation it is gone at once"), Toast->GetRenderOpacity(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismToastStackTest, "PrismUI.Widgets.Toast.Stack", PrismTests::Flags)

bool FPrismToastStackTest::RunTest(const FString& Parameters)
{
	using namespace PrismToastTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create widgets in"), World))
	{
		return false;
	}
	PrismSounds::FScopedRecorder Sounds;
	TStrongObjectPtr<UPrismToastHost> Host(CreateWidget<UPrismToastHost>(World, UPrismToastHost::StaticClass()));
	TSharedPtr<SWidget> Slate = Host->TakeWidget();
	FPrismNotificationQueue Queue;

	Queue.Add(Make(TEXT("A")));
	Queue.Add(Make(TEXT("B"), EPrismNotificationKind::Error));
	Queue.Add(Make(TEXT("C"), EPrismNotificationKind::Warning));
	Queue.Add(Make(TEXT("D")));
	Update(*Host, Queue, 0.f);
	TestEqual(TEXT("At the top, a new one goes below the others, and the fourth waits"), Describe(*Host), FString(TEXT("A B C")));
	TestEqual(TEXT("Three at once make one sound, the most serious one's"), Sounds.Take(), FString(TEXT("Sound.Error")));
	TestEqual(TEXT("They fade in"), Host->FindToast(TEXT("A"))->GetMotionProgress(), 0.f);
	Update(*Host, Queue, 1.f);
	TestEqual(TEXT("...until they are there"), Host->FindToast(TEXT("A"))->GetMotionProgress(), 1.f);

	FPrismNotification Changed = Make(TEXT("B"), EPrismNotificationKind::Error);
	Changed.Title = FText::FromString(TEXT("Changed"));
	UPrismToast* ToastB = Host->FindToast(TEXT("B"));
	Queue.Add(Changed);
	Update(*Host, Queue, 0.f);
	TestTrue(TEXT("A changed one keeps its toast and its place"), Host->FindToast(TEXT("B")) == ToastB && Describe(*Host) == TEXT("A B C") && ToastB->GetTitleText()->GetText().ToString() == TEXT("Changed"));
	TestEqual(TEXT("...in silence"), Sounds.Take(), FString());

	UPrismToast* ToastA = Host->FindToast(TEXT("A"));
	Queue.Remove(TEXT("A"));
	Update(*Host, Queue, 0.f);
	TestEqual(TEXT("One that leaves fades out while the next comes in"), Describe(*Host), FString(TEXT("(A) B C D")));
	TestEqual(TEXT("...with its sound"), Sounds.Take(), FString(TEXT("Sound.Notify")));
	FTSTicker::GetCoreTicker().Tick(1.f);
	Update(*Host, Queue, 1.f);
	TestEqual(TEXT("...and is taken away"), Describe(*Host), FString(TEXT("B C D")));

	Queue.Remove(TEXT("B"));
	Queue.Add(Make(TEXT("E")));
	Update(*Host, Queue, 0.f);
	TestTrue(TEXT("Its widget is used again for the next one"), Host->FindToast(TEXT("E")) == ToastA && ToastA->GetTitleText()->GetText().ToString() == TEXT("E"));
	TestEqual(TEXT("...which fades in anew"), ToastA->GetMotionProgress(), 0.f);
	Queue.Remove(TEXT("E"));
	Update(*Host, Queue, 0.f);
	Queue.Add(Make(TEXT("E")));
	Update(*Host, Queue, 0.f);
	TestEqual(TEXT("One shown again while it leaves gets a new toast"), Describe(*Host), FString(TEXT("(B) C D (E) E")));

	Host->Clear();
	TestFalse(TEXT("Clear takes all away at once"), Host->HasToasts());

	Host->SetPlacement(EPrismToastPlacement::BottomRight);
	Queue.Reset();
	for (const TCHAR* Id : { TEXT("A"), TEXT("B"), TEXT("C") })
	{
		Queue.Add(Make(Id));
		Update(*Host, Queue, 0.f);
	}
	TestEqual(TEXT("At the bottom, a new one goes above the others"), Describe(*Host), FString(TEXT("C B A")));
	Host->Clear();
	Host->SetNewestAtEdge(true);
	Queue.Reset();
	for (const TCHAR* Id : { TEXT("A"), TEXT("B"), TEXT("C") })
	{
		Queue.Add(Make(Id));
		Update(*Host, Queue, 0.f);
	}
	TestEqual(TEXT("With the newest at the edge, below them"), Describe(*Host), FString(TEXT("A B C")));
	Host->SetPlacement(EPrismToastPlacement::Top);
	Host->Clear();
	Queue.Reset();
	for (const TCHAR* Id : { TEXT("A"), TEXT("B"), TEXT("C") })
	{
		Queue.Add(Make(Id));
		Update(*Host, Queue, 0.f);
	}
	TestEqual(TEXT("...and at the top, above them"), Describe(*Host), FString(TEXT("C B A")));

	TStrongObjectPtr<UPrismToastStyle> Style(NewObject<UPrismToastStyle>());
	Style->Look.PanelWidth = 200.f;
	Host->SetToastStyle(Style.Get());
	TestEqual(TEXT("A style on the host reaches the toasts on screen"), Host->FindToast(TEXT("A"))->GetPanel()->GetSizeConstraints().Width, 200.f);

	// Off screen the host has no Slate widget: showing does nothing, and does not fail.
	Slate.Reset();
	TestFalse(TEXT("Without its Slate widget it lets go of its toasts"), Host->HasToasts());
	Update(*Host, Queue, 0.f);
	TestFalse(TEXT("...and takes no new ones"), Host->HasToasts());
	return true;
}

#endif
