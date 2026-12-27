#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "Input/HittestGrid.h"
#include "Slate/SPrismProgressBar.h"
#include "Slate/SPrismSkeleton.h"
#include "Slate/SPrismSpinner.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestListEntry.h"
#include "Tests/PrismTestScreen.h"
#include "UObject/Package.h"
#include "Widgets/PrismProgressBar.h"
#include "Widgets/PrismScreenStack.h"
#include "Widgets/PrismSkeleton.h"
#include "Widgets/PrismSpinner.h"
#include "Widgets/SVirtualWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismReducedMotionTestsPrivate
{
	/** The switch is the whole editor's: it goes back whatever a test does. */
	struct FRestoreMotion
	{
		const bool bBefore = PrismMotion::IsReduced();
		~FRestoreMotion() { PrismMotion::SetReduced(bBefore); }
	};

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

	/** A stack in a window that is drawn frame by frame in real time: CommonUI moves its screens while it paints. */
	struct FStackWindow
	{
		TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(FVector2D(400.0, 300.0));
		FHittestGrid Grid;
		UPrismScreenStack* Stack = nullptr;
		bool bChanging = false;

		explicit FStackWindow(UWorld* World)
		{
			UPrismTestListHost* Host = CreateWidget<UPrismTestListHost>(World, UPrismTestListHost::StaticClass());
			Stack = Host->WidgetTree->ConstructWidget<UPrismScreenStack>(UPrismScreenStack::StaticClass());
			// The kind of transition is a designer's setting without a setter; a slide leaves a place to check.
			const FEnumProperty* Type = FindFProperty<FEnumProperty>(UPrismScreenStack::StaticClass(), TEXT("TransitionType"));
			if (ensure(Type))
			{
				*Type->ContainerPtrToValuePtr<ECommonSwitcherTransition>(Stack) = ECommonSwitcherTransition::Horizontal;
			}
			Host->WidgetTree->RootWidget = Stack;
			Window->SetContent(Host->TakeWidget());
			Stack->OnTransitioningChanged.AddLambda([this](UCommonActivatableWidgetContainerBase*, bool bIsTransitioning) { bChanging = bIsTransitioning; });
		}

		~FStackWindow()
		{
			Stack->OnTransitioningChanged.Clear();
		}

		void Frame()
		{
			FPlatformProcess::Sleep(0.005f);
			// The widgets' part too: it is what marks the timers of every widget as due, this window's included.
			FSlateApplication::Get().Tick(ESlateTickType::TimeAndWidgets);
			Window->SlatePrepass(1.f);
			const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(400.f, 300.f), FSlateLayoutTransform());
			FSlateWindowElementList Elements(Window);
			const FPaintArgs Args(nullptr, Grid, FVector2D::ZeroVector, FSlateApplication::Get().GetCurrentTime(), 0.005f);
			Window->Paint(Args, Geometry, FSlateRect(0.f, 0.f, 400.f, 300.f), Elements, 0, FWidgetStyle(), true);
		}

		/** Draws until the change of screens is over. The seconds it took, or -1 when it does not end. */
		double Finish()
		{
			const double Start = FPlatformTime::Seconds();
			while (bChanging && FPlatformTime::Seconds() - Start < 3.0)
			{
				Frame();
			}
			return bChanging ? -1.0 : FPlatformTime::Seconds() - Start;
		}

		/** Where the engine's switcher, the parent of the screens, has moved them. */
		FVector2D GetOffset(const UCommonActivatableWidget& Screen) const
		{
			const TSharedPtr<SWidget> Slate = Screen.GetCachedWidget();
			const TSharedPtr<SWidget> Switcher = Slate.IsValid() ? Slate->GetParentWidget() : nullptr;
			const TOptional<FSlateRenderTransform> Transform = Switcher.IsValid() ? Switcher->GetRenderTransform() : TOptional<FSlateRenderTransform>();
			return Transform.IsSet() ? FVector2D(Transform->GetTranslation()) : FVector2D::ZeroVector;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismReducedMotionTest, "PrismUI.Motion.Reduced", PrismTests::Flags)
bool FPrismReducedMotionTest::RunTest(const FString& Parameters)
{
	const PrismReducedMotionTestsPrivate::FRestoreMotion Restore;
	PrismMotion::SetReduced(false);

	const UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();
	FPrismTransition Transition;
	Transition.Delay = 0.5f;
	FPrismResolvedTransition Resolved;
	Transition.Resolve(Theme, Resolved);
	TestTrue(TEXT("Full motion: the theme's time"), Resolved.Duration == 0.1f && Resolved.Delay == 0.5f);

	UPrismProgressBar* Bar = NewObject<UPrismProgressBar>(GetTransientPackage());
	UPrismSpinner* Spinner = NewObject<UPrismSpinner>(GetTransientPackage());
	UPrismSkeleton* Skeleton = NewObject<UPrismSkeleton>(GetTransientPackage());
	{
		const TSharedRef<SWidget> BarSlate = Bar->TakeWidget();
		const TSharedRef<SWidget> SpinnerSlate = Spinner->TakeWidget();
		const TSharedRef<SWidget> SkeletonSlate = Skeleton->TakeWidget();
		Skeleton->SetActive(true);
		TestTrue(TEXT("Full motion: the skeleton shimmers"), Skeleton->GetSlateSkeleton()->IsAnimating());
		const float Period = Spinner->GetSlateSpinner()->GetParams().GetPeriod();

		// As a settings screen does it, by the variable's name alone.
		IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("Prism.ReducedMotion"));
		if (!TestNotNull(TEXT("The console variable exists"), Variable))
		{
			return false;
		}
		Variable->Set(TEXT("1"), ECVF_SetByGameSetting);
		TestTrue(TEXT("Blueprint sees it"), UPrismThemeLibrary::IsMotionReduced());
		Transition.Resolve(Theme, Resolved);
		TestTrue(TEXT("Reduced: a change is at once, without its wait"), Resolved.IsInstant());
		Bar->SetPercent(1.f);
		TestTrue(TEXT("...so a bar jumps to its value"), !Bar->GetSlateProgressBar()->IsAnimating() && Bar->GetSlateProgressBar()->GetDisplayedPercent() == 1.f);
		TestEqual(TEXT("Widgets on screen follow: the spinner turns slower"), Spinner->GetSlateSpinner()->GetParams().GetPeriod(), Period * 3.f, 0.001f);
		TestFalse(TEXT("...and the skeleton stands still"), Skeleton->GetSlateSkeleton()->IsAnimating());

		UPrismThemeLibrary::SetReducedMotion(false);
		TestEqual(TEXT("And back: the spinner"), Spinner->GetSlateSpinner()->GetParams().GetPeriod(), Period, 0.001f);
		TestTrue(TEXT("...the skeleton"), Skeleton->GetSlateSkeleton()->IsAnimating());
		Bar->SetPercent(0.f);
		TestTrue(TEXT("...and the bar"), Bar->GetSlateProgressBar()->IsAnimating());
	}
	Bar->ReleaseSlateResources(true);
	Spinner->ReleaseSlateResources(true);
	Skeleton->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScreenStackTest, "PrismUI.ScreenStack.Theme", PrismTests::Flags)
bool FPrismScreenStackTest::RunTest(const FString& Parameters)
{
	const PrismReducedMotionTestsPrivate::FRestoreMotion Restore;
	PrismMotion::SetReduced(false);

	TestTrue(TEXT("Easing.Standard is CommonUI's cubic ease out"), UPrismScreenStack::FindNearestCurve(FPrismEasingCurve(EPrismEasing::EaseOutCubic)) == ETransitionCurve::CubicOut);
	TestTrue(TEXT("Linear stays linear"), UPrismScreenStack::FindNearestCurve(FPrismEasingCurve(EPrismEasing::Linear)) == ETransitionCurve::Linear);
	FPrismEasingCurve Css(EPrismEasing::CubicBezier);
	Css.Bezier = FVector4(0.42, 0.0, 1.0, 1.0);
	TestTrue(TEXT("A CSS ease-in takes the nearest, a quadratic ease in"), UPrismScreenStack::FindNearestCurve(Css) == ETransitionCurve::QuadIn);

	UPrismScreenStack* Stack = NewObject<UPrismScreenStack>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Stack->TakeWidget();
		TestEqual(TEXT("The theme's Duration.Slow"), Stack->GetTransitionDuration(), 0.3f, 0.0001f);
		PrismMotion::SetReduced(true);
		TestEqual(TEXT("Reduced motion: screens change at once"), Stack->GetTransitionDuration(), 0.f);
		PrismMotion::SetReduced(false);
		TestEqual(TEXT("...and with full motion again as before"), Stack->GetTransitionDuration(), 0.3f, 0.0001f);
		Stack->SetTransition(FPrismTransition(NAME_None, 0.7f, NAME_None));
		TestEqual(TEXT("A time of its own"), Stack->GetTransitionDuration(), 0.7f, 0.0001f);
	}
	Stack->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScreenStackChangeTest, "PrismUI.ScreenStack.Change", PrismTests::Flags)
bool FPrismScreenStackChangeTest::RunTest(const FString& Parameters)
{
	using namespace PrismReducedMotionTestsPrivate;
	const FRestoreMotion Restore;
	PrismMotion::SetReduced(false);
	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the screens in"), World))
	{
		return false;
	}

	FStackWindow Window(World);
	Window.Stack->SetTransition(FPrismTransition(NAME_None, 0.2f, NAME_None));
	Window.Frame();
	const auto Push = [&Window]() { return Window.Stack->AddWidget<UPrismTestScreen>(UPrismTestScreen::StaticClass()); };

	// The first screen only comes in, there is nothing to leave: half of the time.
	UPrismTestScreen* First = Push();
	TestTrue(TEXT("The first screen moves in"), Window.bChanging);
	Window.Frame();
	TestTrue(TEXT("...from the side"), FMath::Abs(Window.GetOffset(*First).X) > 1.0);
	Window.Finish();
	TestTrue(TEXT("...and is the active one, in its place"), !Window.bChanging && Window.Stack->GetActiveWidget() == First && Window.GetOffset(*First).IsNearlyZero(0.01));

	UPrismTestScreen* Second = Push();
	const double Seconds = Window.Finish();
	TestTrue(*FString::Printf(TEXT("A change takes the transition's 0.2 seconds (%.3f)"), Seconds), Seconds >= 0.19 && Seconds < 1.0);
	TestTrue(TEXT("...and ends on the second screen"), Window.Stack->GetActiveWidget() == Second);

	// The switch goes on while a screen is leaving, then while one is coming: both changes still end, in their place.
	for (const int32 NumFrames : { 2, 24 })
	{
		PrismMotion::SetReduced(false);
		UPrismTestScreen* Next = Push();
		for (int32 Index = 0; Index < NumFrames && Window.bChanging; ++Index)
		{
			Window.Frame();
		}
		PrismMotion::SetReduced(true);
		TestTrue(*FString::Printf(TEXT("Reduced after %d frames: the change ends"), NumFrames), Window.Finish() >= 0.0);
		TestTrue(TEXT("...on the new screen, in its place"), Window.Stack->GetActiveWidget() == Next && Window.GetOffset(*Next).IsNearlyZero(0.01));
	}

	UPrismTestScreen* Last = Push();
	TestTrue(TEXT("Reduced motion: the next screen is there at once"), !Window.bChanging && Window.Stack->GetActiveWidget() == Last);
	Last->DeactivateWidget();
	Window.Frame();
	TestTrue(TEXT("...and going back too"), !Window.bChanging && Window.Stack->GetActiveWidget() != Last);
	return true;
}

#endif
