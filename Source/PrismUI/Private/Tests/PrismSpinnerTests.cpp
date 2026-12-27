#include "Core/PrismBusyGate.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/SPrismSpinner.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismSpinner.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBusyGateTest, "PrismUI.Loading.BusyGate", PrismTests::Flags)
bool FPrismBusyGateTest::RunTest(const FString& Parameters)
{
	FPrismBusyGate Gate;
	Gate.ShowDelay = 0.2f;
	Gate.MinShowTime = 0.5f;

	TestFalse(TEXT("Starting the work does not show it yet"), Gate.SetBusy(true, 10.0));
	TestTrue(TEXT("Waiting for the delay needs updates"), Gate.IsBusy() && !Gate.IsShown() && Gate.NeedsUpdates());
	TestFalse(TEXT("Before the delay it stays hidden"), Gate.Update(10.1));
	TestTrue(TEXT("At the delay it shows"), Gate.Update(10.2) && Gate.IsShown());
	TestFalse(TEXT("Busy and shown needs no updates"), Gate.NeedsUpdates());

	TestFalse(TEXT("Work ending soon after it showed keeps it"), Gate.SetBusy(false, 10.3));
	TestTrue(TEXT("Within the minimum time it stays, and needs updates"), Gate.IsShown() && Gate.NeedsUpdates());
	TestFalse(TEXT("Still within the minimum time"), Gate.Update(10.6));
	TestTrue(TEXT("After the minimum time it goes"), Gate.Update(10.7) && !Gate.IsShown());
	TestFalse(TEXT("Stopped needs no updates"), Gate.NeedsUpdates());

	// Quick work: over before the delay.
	Gate.SetBusy(true, 20.0);
	Gate.Update(20.1);
	TestFalse(TEXT("Quick work ends without a change"), Gate.SetBusy(false, 20.15));
	TestTrue(TEXT("Quick work never showed"), !Gate.IsShown() && !Gate.NeedsUpdates());

	// Work that starts again while the indicator is lingering keeps it on screen without a gap.
	Gate.SetBusy(true, 30.0);
	Gate.Update(30.2);
	Gate.SetBusy(false, 30.3);
	TestFalse(TEXT("Starting again while lingering changes nothing"), Gate.SetBusy(true, 30.4));
	TestFalse(TEXT("It no longer runs out"), Gate.Update(31.5));
	TestTrue(TEXT("It stays shown while busy"), Gate.IsShown() && !Gate.NeedsUpdates());

	// No delay, no minimum: the indicator follows the work exactly.
	FPrismBusyGate Instant;
	TestTrue(TEXT("No delay shows at once"), Instant.SetBusy(true, 0.0) && Instant.IsShown());
	TestTrue(TEXT("No minimum hides at once"), Instant.SetBusy(false, 0.0) && !Instant.IsShown());
	TestFalse(TEXT("Setting the same state again changes nothing"), Instant.SetBusy(false, 1.0));

	Gate.Reset();
	TestTrue(TEXT("Reset ends everything"), !Gate.IsBusy() && !Gate.IsShown() && !Gate.NeedsUpdates());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpinnerSlateTest, "PrismUI.Loading.SpinnerSlate", PrismTests::Flags)
bool FPrismSpinnerSlateTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SPrismSpinner> Spinner = SNew(SPrismSpinner);
	FPrismSpinnerParams Params;
	Params.Size = 32.f;
	Params.RevolutionTime = 1.f;
	Spinner->SetParams(Params);
	Spinner->SetTiming(0.2f, 0.5f);

	TestFalse(TEXT("A new spinner is stopped and needs no timer"), Spinner->IsActive() || Spinner->IsShown() || Spinner->IsAnimating());
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("A stopped spinner keeps its room by default"), Spinner->GetDesiredSize().Equals(FVector2D(32.0, 32.0), 0.01f));

	Spinner->SetActive(true);
	TestTrue(TEXT("Active: waiting for the delay runs the timer"), Spinner->IsActive() && !Spinner->IsShown() && Spinner->IsAnimating());
	Spinner->AdvanceTime(0.1f);
	TestFalse(TEXT("Not shown before the delay"), Spinner->IsShown());
	TestEqual(TEXT("It does not turn before it shows"), Spinner->GetPhase(), 0.f, 0.0001f);
	Spinner->AdvanceTime(0.1f);
	TestTrue(TEXT("Shown after the delay"), Spinner->IsShown() && Spinner->IsAnimating());
	Spinner->AdvanceTime(0.25f);
	TestEqual(TEXT("It turns with time"), Spinner->GetPhase(), 0.25f, 0.001f);
	Spinner->AdvanceTime(1.f);
	TestEqual(TEXT("A full turn wraps around"), Spinner->GetPhase(), 0.25f, 0.001f);

	Spinner->SetActive(false);
	TestFalse(TEXT("Shown longer than the minimum, it stops at once and needs no timer"), Spinner->IsShown() || Spinner->IsAnimating());

	// Work that ends soon after the spinner appeared.
	Spinner->SetActive(true);
	Spinner->AdvanceTime(0.2f);
	Spinner->AdvanceTime(0.1f);
	Spinner->SetActive(false);
	TestTrue(TEXT("Ending the work leaves it for the minimum time"), !Spinner->IsActive() && Spinner->IsShown() && Spinner->IsAnimating());
	Spinner->AdvanceTime(0.4f);
	TestFalse(TEXT("After the minimum time it stops and needs no timer"), Spinner->IsShown() || Spinner->IsAnimating());

	// A spinner that gives up its room while stopped.
	Spinner->SetKeepSpaceWhenStopped(false);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Stopped, it takes no room"), Spinner->GetDesiredSize().IsNearlyZero());
	Spinner->SetActiveImmediate(true);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Shown, it takes its size"), Spinner->IsShown() && Spinner->GetDesiredSize().Equals(FVector2D(32.0, 32.0), 0.01f));
	Spinner->SetActiveImmediate(false);
	TestFalse(TEXT("Immediate stop skips the minimum time"), Spinner->IsShown() || Spinner->IsAnimating());

	// The immediate path does not change the timing for the next real start.
	Spinner->SetActive(true);
	TestFalse(TEXT("The delay still applies after an immediate change"), Spinner->IsShown());
	Spinner->SetActive(false);
	TestFalse(TEXT("Quick work never showed"), Spinner->IsShown() || Spinner->IsAnimating());

	// Each path kind asks for its own size and builds its path inside it.
	FPrismSpinnerParams Outline;
	Outline.Kind = EPrismSpinnerKind::Outline;
	Outline.Size = 80.f;
	Outline.Height = 40.f;
	Outline.Thickness = 4.f;
	Outline.CornerRadius = 0.f;
	Spinner->SetKeepSpaceWhenStopped(true);
	Spinner->SetParams(Outline);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Outline: desired size is Size x Height"), Spinner->GetDesiredSize().Equals(FVector2D(80.0, 40.0), 0.01f));
	PrismPath::FPath Path;
	Spinner->BuildPath(FVector2f(80.f, 40.f), Path);
	// The path runs along the middle of the line: a 76 x 36 rectangle.
	TestTrue(TEXT("Outline Rectangle: the path is the box less the line"), Path.bClosed && FMath::IsNearlyEqual(Path.Length, 2.f * (76.f + 36.f), 0.01f));
	TestTrue(TEXT("Outline Rectangle: it starts half way along the top"), Path.Points[0].Equals(FVector2f(40.f, 2.f), 0.01f));
	Spinner->BuildPath(FVector2f(200.f, 100.f), Path);
	TestTrue(TEXT("Outline: a bigger room centres the shape at its own size"), FMath::IsNearlyEqual(Path.Length, 2.f * (76.f + 36.f), 0.01f) && Path.Points[0].Equals(FVector2f(100.f, 32.f), 0.01f));

	Outline.OutlineShape = EPrismOutlineShape::Polygon;
	Outline.Sides = 5;
	Spinner->SetParams(Outline);
	Spinner->BuildPath(FVector2f(80.f, 40.f), Path);
	TestTrue(TEXT("Outline Polygon: five sides, starting at the top corner"), Path.bClosed && Path.Points.Num() >= 5 && Path.Points[1].Equals(FVector2f(40.f, 2.f), 0.01f));

	FPrismSpinnerParams Bar;
	Bar.Kind = EPrismSpinnerKind::Bar;
	Bar.BarLength = 100.f;
	Bar.Thickness = 6.f;
	Spinner->SetParams(Bar);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Bar: desired size is Bar Length x Thickness"), Spinner->GetDesiredSize().Equals(FVector2D(100.0, 6.0), 0.01f));
	Spinner->BuildPath(FVector2f(100.f, 6.f), Path);
	TestTrue(TEXT("Bar: an open line through the middle, end to end"), !Path.bClosed && FMath::IsNearlyEqual(Path.Length, 100.f) && FMath::IsNearlyEqual(Path.Points[0].Y, 3.f));
	Bar.bRoundCaps = true;
	Spinner->SetParams(Bar);
	Spinner->BuildPath(FVector2f(100.f, 6.f), Path);
	TestTrue(TEXT("Bar with round caps: the line stops half a thickness short, so the caps end at the bar's ends"), FMath::IsNearlyEqual(Path.Length, 94.f));

	FPrismSpinnerParams Ring;
	Ring.Size = 32.f;
	Ring.Thickness = 4.f;
	Spinner->SetParams(Ring);
	Spinner->BuildPath(FVector2f(32.f, 32.f), Path);
	TestTrue(TEXT("Ring: a closed circle of radius 14 (the middle of the line), from the top"),
		Path.bClosed && FMath::IsNearlyEqual(Path.Length, UE_TWO_PI * 14.f, UE_TWO_PI * 14.f * 0.01f) && Path.Points[0].Equals(FVector2f(16.f, 2.f), 0.01f));
	TestEqual(TEXT("A line wider than half the shape is fitted"), Spinner->GetLineWidth(FVector2f(6.f, 6.f)), 3.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpinnerArcTest, "PrismUI.Loading.SpinnerArc", PrismTests::Flags)
bool FPrismSpinnerArcTest::RunTest(const FString& Parameters)
{
	FPrismSpinnerParams Params;
	Params.ArcLength = 0.3f;
	FPrismArcSpan Span = FPrismArcSpan::Compute(Params, 0.25f, 0.7);
	TestTrue(TEXT("Fixed: the piece keeps Arc Length and starts at the phase"), FMath::IsNearlyEqual(Span.Length, 0.3f) && FMath::IsNearlyEqual(Span.Start, 0.25f));

	Params.ArcMotion = EPrismArcMotion::Grow;
	Params.MinArcLength = 0.1f;
	Span = FPrismArcSpan::Compute(Params, 0.f, 0.0);
	TestTrue(TEXT("Grow: a round starts at the shortest"), FMath::IsNearlyEqual(Span.Length, 0.1f) && FMath::IsNearlyEqual(Span.Start, 0.f));
	Span = FPrismArcSpan::Compute(Params, 0.f, 0.5);
	TestTrue(TEXT("Grow: half way it is longest, its tail where it was"), FMath::IsNearlyEqual(Span.Length, 0.3f) && FMath::IsNearlyEqual(Span.Start, 0.f));
	Span = FPrismArcSpan::Compute(Params, 0.f, 0.75);
	TestTrue(TEXT("Grow: shrinking, the head stays (tail + length = 0.3)"), FMath::IsNearlyEqual(Span.Start + Span.Length, 0.3f, 0.0001f) && Span.Length < 0.3f);
	const FPrismArcSpan End = FPrismArcSpan::Compute(Params, 0.f, 0.99999);
	const FPrismArcSpan Next = FPrismArcSpan::Compute(Params, 0.f, 1.0);
	TestTrue(TEXT("Grow: one round moves the piece on by the difference, with no jump"), FMath::IsNearlyEqual(Next.Start, 0.2f, 0.0001f) && FMath::IsNearlyEqual(End.Start, Next.Start, 0.001f) && FMath::IsNearlyEqual(End.Length, Next.Length, 0.001f));
	Span = FPrismArcSpan::Compute(Params, 0.f, 1000000.0);
	TestTrue(TEXT("Grow: after a million rounds the start is still on the path"), Span.Start >= 0.f && Span.Start < 1.f);

	Params.MinArcLength = 0.5f;
	Span = FPrismArcSpan::Compute(Params, 0.f, 0.25);
	TestTrue(TEXT("Grow: a shortest above Arc Length is held to it"), FMath::IsNearlyEqual(Span.Length, 0.3f));

	FPrismSpinnerParams Bar;
	Bar.Kind = EPrismSpinnerKind::Bar;
	Bar.ArcLength = 0.25f;
	Span = FPrismArcSpan::Compute(Bar, 0.f, 0.0);
	TestTrue(TEXT("Bar: at the start the whole piece is before the bar"), FMath::IsNearlyEqual(Span.Start + Span.Length, 0.f));
	Span = FPrismArcSpan::Compute(Bar, 1.f, 0.0);
	TestTrue(TEXT("Bar: at the end the whole piece is past the bar"), FMath::IsNearlyEqual(Span.Start, 1.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpinnerDotsTest, "PrismUI.Loading.SpinnerDots", PrismTests::Flags)
bool FPrismSpinnerDotsTest::RunTest(const FString& Parameters)
{
	// Bounce: the first dot is at the top of its jump at 0.3 of a round, the others still resting or rising.
	const FPrismDotPose Peak = FPrismDotPose::Compute(EPrismDotsMotion::Bounce, 0.3f, 0);
	TestTrue(TEXT("Bounce: the first dot peaks at full strength"), FMath::IsNearlyEqual(Peak.Lift, 0.75f, 0.001f) && FMath::IsNearlyEqual(Peak.Opacity, 1.f, 0.001f));
	TestEqual(TEXT("Bounce: dots never change size"), Peak.Scale, 1.f, 0.0001f);
	const FPrismDotPose Rest = FPrismDotPose::Compute(EPrismDotsMotion::Bounce, 0.8f, 0);
	TestTrue(TEXT("Bounce: after its arch a dot rests, faint"), FMath::IsNearlyZero(Rest.Lift) && FMath::IsNearlyEqual(Rest.Opacity, 0.45f, 0.001f));
	const FPrismDotPose Later = FPrismDotPose::Compute(EPrismDotsMotion::Bounce, 0.3f, 1);
	TestTrue(TEXT("The second dot is behind the first"), Later.Lift < Peak.Lift && Later.Lift > 0.f);
	const FPrismDotPose Second = FPrismDotPose::Compute(EPrismDotsMotion::Bounce, 0.3f + 1.f / 7.f, 1);
	TestEqual(TEXT("...by a seventh of a round"), Second.Lift, Peak.Lift, 0.001f);

	// Fade: in place, growing and brightening.
	const FPrismDotPose FadePeak = FPrismDotPose::Compute(EPrismDotsMotion::Fade, 0.3f, 0);
	const FPrismDotPose FadeRest = FPrismDotPose::Compute(EPrismDotsMotion::Fade, 0.8f, 0);
	TestTrue(TEXT("Fade: no dot leaves its line"), FMath::IsNearlyZero(FadePeak.Lift) && FMath::IsNearlyZero(FadeRest.Lift));
	TestTrue(TEXT("Fade: full size and strength at the peak"), FMath::IsNearlyEqual(FadePeak.Scale, 1.f, 0.001f) && FMath::IsNearlyEqual(FadePeak.Opacity, 1.f, 0.001f));
	TestTrue(TEXT("Fade: smaller and fainter at rest"), FMath::IsNearlyEqual(FadeRest.Scale, 0.8f, 0.001f) && FMath::IsNearlyEqual(FadeRest.Opacity, 0.25f, 0.001f));

	// Size: three dots and two gaps across; bouncing dots ask for room to jump.
	const TSharedRef<SPrismSpinner> Spinner = SNew(SPrismSpinner);
	FPrismSpinnerParams Params;
	Params.Kind = EPrismSpinnerKind::Dots;
	Params.DotSize = 8.f;
	Params.DotGap = 6.f;
	Params.CycleTime = 1.f;
	Spinner->SetParams(Params);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Bounce dots: 36 by 14"), Spinner->GetDesiredSize().Equals(FVector2D(36.0, 14.0), 0.01f));
	Params.DotMotion = EPrismDotsMotion::Fade;
	Spinner->SetParams(Params);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Fade dots: 36 by 8"), Spinner->GetDesiredSize().Equals(FVector2D(36.0, 8.0), 0.01f));

	// The round uses Cycle Time, not the ring's Revolution Time.
	Spinner->SetActiveImmediate(true);
	Spinner->AdvanceTime(0.25f);
	TestEqual(TEXT("A quarter second is a quarter round"), Spinner->GetPhase(), 0.25f, 0.001f);
	Spinner->SetActiveImmediate(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpinnerWidgetTest, "PrismUI.Widgets.Spinner", PrismTests::Flags)
bool FPrismSpinnerWidgetTest::RunTest(const FString& Parameters)
{
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismSpinner* Widget = NewObject<UPrismSpinner>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismSpinner> Spinner = Widget->GetSlateSpinner();
		if (!TestTrue(TEXT("The widget has a Slate spinner"), Spinner.IsValid()))
		{
			return false;
		}
		TestEqual(TEXT("The spinner registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);
		TestFalse(TEXT("It starts stopped"), Widget->IsActive() || Widget->IsShown() || Spinner->IsAnimating());

		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Default size"), Slate->GetDesiredSize().Equals(FVector2D(24.0, 24.0), 0.01f));

		Widget->SetActive(true);
		TestTrue(TEXT("Set Active waits for the default delay"), Widget->IsActive() && !Widget->IsShown() && Spinner->IsAnimating());
		Spinner->AdvanceTime(0.2f);
		TestTrue(TEXT("...then shows"), Widget->IsShown());
		Widget->SetActive(false);
		TestTrue(TEXT("Stopping keeps it for the default minimum time"), Widget->IsShown());
		Spinner->AdvanceTime(0.5f);
		TestFalse(TEXT("...then it goes"), Widget->IsShown() || Spinner->IsAnimating());

		// A style asset replaces the widget's own look.
		UPrismSpinnerStyle* Style = NewObject<UPrismSpinnerStyle>(GetTransientPackage());
		Style->Look.Size = FPrismScalar(48.f);
		Widget->SetStyle(Style);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A style asset takes over"), Slate->GetDesiredSize().Equals(FVector2D(48.0, 48.0), 0.01f));
	}
	Widget->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the spinner"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);

	// Set active in the designer or the defaults: shows from the first frame, without the delay.
	UPrismSpinner* Preview = NewObject<UPrismSpinner>(GetTransientPackage());
	Preview->SetActive(true);
	Preview->TakeWidget();
	TestTrue(TEXT("A spinner built active shows at once"), Preview->IsShown());
	Preview->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpinnerExtrasTest, "PrismUI.Loading.SpinnerExtras", PrismTests::Flags)
bool FPrismSpinnerExtrasTest::RunTest(const FString& Parameters)
{
	// Dot Count: the last dot of five starts where the third of three does, so a round is still one wave.
	for (const float Phase : { 0.1f, 0.35f, 0.6f })
	{
		const FPrismDotPose LastOfFive = FPrismDotPose::Compute(EPrismDotsMotion::Bounce, Phase, 4, 5);
		const FPrismDotPose LastOfThree = FPrismDotPose::Compute(EPrismDotsMotion::Bounce, Phase, 2, 3);
		TestTrue(FString::Printf(TEXT("Dots: the last of five moves as the last of three (phase %.2f)"), Phase), FMath::IsNearlyEqual(LastOfFive.Lift, LastOfThree.Lift, 0.0001f));
	}
	const TSharedRef<SPrismSpinner> Spinner = SNew(SPrismSpinner);
	FPrismSpinnerParams Dots;
	Dots.Kind = EPrismSpinnerKind::Dots;
	Dots.DotCount = 5;
	Dots.DotMotion = EPrismDotsMotion::Fade;
	Spinner->SetParams(Dots);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Dots: five dots of 8 with gaps of 6 are 64 wide"), Spinner->GetDesiredSize().Equals(FVector2D(64.0, 8.0), 0.01f));
	Dots.DotCount = 20;
	Spinner->SetParams(Dots);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Dots: a count above 7 is held to 7"), FMath::IsNearlyEqual(Spinner->GetDesiredSize().X, 7.0 * 8.0 + 6.0 * 6.0, 0.01));

	// Arc Count around a ring: evenly spaced, never touching.
	FPrismSpinnerParams Ring;
	Ring.ArcCount = 3;
	Ring.ArcLength = 0.5f;
	const FPrismArcSpan First = FPrismArcSpan::Compute(Ring, 0.1f, 0.0, 0);
	const FPrismArcSpan Second = FPrismArcSpan::Compute(Ring, 0.1f, 0.0, 1);
	const FPrismArcSpan Third = FPrismArcSpan::Compute(Ring, 0.1f, 0.0, 2);
	TestTrue(TEXT("Ring: three pieces a third of a lap apart"), FMath::IsNearlyEqual(Second.Start - First.Start, 1.f / 3.f, 0.0001f) && FMath::IsNearlyEqual(Third.Start, FMath::Frac(0.1f + 2.f / 3.f), 0.0001f));
	TestTrue(TEXT("Ring: a piece too long for its third is held below it"), First.Length < 1.f / 3.f && First.Length > 0.3f);

	// Arc Count along a bar: pieces queue, each its longest plus the gap behind the one before.
	FPrismSpinnerParams Bar;
	Bar.Kind = EPrismSpinnerKind::Bar;
	Bar.ArcCount = 3;
	Bar.ArcLength = 0.2f;
	Bar.ArcGap = 0.1f;
	const FPrismArcSpan Lead = FPrismArcSpan::Compute(Bar, 0.5f, 0.0, 0);
	const FPrismArcSpan Follower = FPrismArcSpan::Compute(Bar, 0.5f, 0.0, 1);
	TestTrue(TEXT("Bar: the second piece follows 0.3 behind the first"), FMath::IsNearlyEqual(Lead.Start - Follower.Start, 0.3f, 0.0001f));
	TestTrue(TEXT("Bar: at the start every piece is before the bar"), FPrismArcSpan::Compute(Bar, 0.f, 0.0, 0).Start + 0.2f <= 0.0001f);
	TestTrue(TEXT("Bar: at the end the last piece has left the bar"), FPrismArcSpan::Compute(Bar, 1.f, 0.0, 2).Start >= 1.f - 0.0001f);

	// Bar Shape Wave: the room grows by the wave; the line goes up and down by Wave Height and ends on the middle.
	FPrismSpinnerParams Wave;
	Wave.Kind = EPrismSpinnerKind::Bar;
	Wave.BarLength = 100.f;
	Wave.Thickness = 4.f;
	Wave.BarShape = EPrismBarShape::Wave;
	Wave.WaveHeight = 6.f;
	Wave.WaveCount = 2.f;
	Spinner->SetParams(Wave);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Wave: 100 x (4 + 2 x 6)"), Spinner->GetDesiredSize().Equals(FVector2D(100.0, 16.0), 0.01f));
	PrismPath::FPath Path;
	Spinner->BuildPath(FVector2f(100.f, 16.f), Path);
	float Top = TNumericLimits<float>::Max();
	float Bottom = TNumericLimits<float>::Lowest();
	for (const FVector2f& Point : Path.Points)
	{
		Top = FMath::Min(Top, Point.Y);
		Bottom = FMath::Max(Bottom, Point.Y);
	}
	TestTrue(FString::Printf(TEXT("Wave: from 2 to 14 (%.2f to %.2f)"), Top, Bottom), FMath::IsNearlyEqual(Top, 2.f, 0.05f) && FMath::IsNearlyEqual(Bottom, 14.f, 0.05f));
	TestTrue(TEXT("Wave: both ends on the middle"), FMath::IsNearlyEqual(Path.Points[0].Y, 8.f, 0.01f) && FMath::IsNearlyEqual(Path.Points.Last().Y, 8.f, 0.01f));
	TestTrue(TEXT("Wave: longer than a straight bar"), !Path.bClosed && Path.Length > 101.f);
	Spinner->BuildPath(FVector2f(100.f, 10.f), Path);
	Bottom = TNumericLimits<float>::Lowest();
	for (const FVector2f& Point : Path.Points)
	{
		Bottom = FMath::Max(Bottom, Point.Y);
	}
	TestTrue(TEXT("Wave: a smaller room flattens it to fit"), Bottom <= 8.f + 0.05f);

	// Bar Shape Arc: the middle rises by Bend above the ends; a negative Bend dips.
	FPrismSpinnerParams Arc = Wave;
	Arc.BarShape = EPrismBarShape::Arc;
	Arc.Bend = 10.f;
	Spinner->SetParams(Arc);
	Spinner->SlatePrepass(1.f);
	TestTrue(TEXT("Arc: 100 x (4 + 10)"), Spinner->GetDesiredSize().Equals(FVector2D(100.0, 14.0), 0.01f));
	Spinner->BuildPath(FVector2f(100.f, 14.f), Path);
	const FVector2f Middle = Path.Points[Path.Points.Num() / 2];
	TestTrue(FString::Printf(TEXT("Arc: ends at 12, middle at 2 (%.2f, %.2f)"), Path.Points[0].Y, Middle.Y), FMath::IsNearlyEqual(Path.Points[0].Y, 12.f, 0.05f) && FMath::IsNearlyEqual(Middle.Y, 2.f, 0.05f));
	Arc.Bend = -10.f;
	Spinner->SetParams(Arc);
	Spinner->BuildPath(FVector2f(100.f, 14.f), Path);
	TestTrue(TEXT("Arc: a negative Bend dips below the ends"), Path.Points[Path.Points.Num() / 2].Y > Path.Points[0].Y + 9.f);
	return true;
}

#endif
