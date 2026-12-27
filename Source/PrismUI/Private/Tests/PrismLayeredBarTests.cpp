#include "Core/PrismMotion.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/PrismLayeredBarRanges.h"
#include "Slate/SPrismLayeredBar.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismLayeredBar.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismLayeredBarTestsPrivate
{
	using FRules = TArray<FPrismBarLayerRule, TInlineAllocator<8>>;
	using FRanges = TArray<FPrismBarRange, TInlineAllocator<8>>;

	FPrismBarLayerRule Rule(EPrismBarLayerKind Kind, int32 Target = INDEX_NONE, EPrismBarAttachSide Side = EPrismBarAttachSide::Inward)
	{
		FPrismBarLayerRule Result;
		Result.Kind = Kind;
		Result.Target = Target;
		Result.Side = Side;
		return Result;
	}

	bool RangeIs(const FPrismBarRange& Range, float From, float To)
	{
		return FMath::IsNearlyEqual(Range.From, From, 0.0001f) && FMath::IsNearlyEqual(Range.To, To, 0.0001f);
	}

	FRanges Compute(const FRules& Rules, std::initializer_list<float> Values)
	{
		const TArray<float> ValueArray(Values);
		FRanges Ranges;
		PrismLayeredBarRanges::Compute(Rules, ValueArray, Ranges);
		return Ranges;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayeredBarRangesTest, "PrismUI.LayeredBar.Ranges", PrismTests::Flags)
bool FPrismLayeredBarRangesTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayeredBarTestsPrivate;
	using EKind = EPrismBarLayerKind;
	using ESide = EPrismBarAttachSide;

	// Health, poison inward from health's end, healing outward past it, a hunger cap, a damage trail under health.
	const FRules Bar = {
		Rule(EKind::Trail, 1),
		Rule(EKind::Fill),
		Rule(EKind::Attached, 1, ESide::Inward),
		Rule(EKind::Attached, 1, ESide::Outward),
		Rule(EKind::Cap) };

	FRanges Ranges = Compute(Bar, { 0.8f, 0.6f, 0.2f, 0.1f, 0.f });
	TestTrue(TEXT("Fill: from the start to its value"), RangeIs(Ranges[1], 0.f, 0.6f));
	TestTrue(TEXT("Inward: the last part of its target"), RangeIs(Ranges[2], 0.4f, 0.6f));
	TestTrue(TEXT("Outward: past its target's end"), RangeIs(Ranges[3], 0.6f, 0.7f));
	TestTrue(TEXT("Trail: from its target's end to its own"), RangeIs(Ranges[0], 0.6f, 0.8f));
	TestTrue(TEXT("A cap of 0 is empty"), Ranges[4].IsEmpty());

	// A cap of 0.3: nothing reaches past 0.7.
	Ranges = Compute(Bar, { 0.9f, 0.8f, 0.2f, 0.1f, 0.3f });
	TestTrue(TEXT("Cap: its value off the end"), RangeIs(Ranges[4], 0.7f, 1.f));
	TestTrue(TEXT("Fill stops at the cap"), RangeIs(Ranges[1], 0.f, 0.7f));
	TestTrue(TEXT("Inward follows the cut fill"), RangeIs(Ranges[2], 0.5f, 0.7f));
	TestTrue(TEXT("Outward has no room past the cap"), Ranges[3].IsEmpty());
	TestTrue(TEXT("The trail stops at the cap"), Ranges[0].IsEmpty());

	Ranges = Compute(Bar, { 0.6f, 0.6f, 0.2f, 0.5f, 0.f });
	TestTrue(TEXT("Outward stops at the end of the bar"), RangeIs(Ranges[3], 0.6f, 1.f));
	TestTrue(TEXT("A trail that has caught up is empty"), Ranges[0].IsEmpty());

	Ranges = Compute(Bar, { 0.f, 0.1f, 0.3f, 0.f, 0.f });
	TestTrue(TEXT("Inward never passes its target's start"), RangeIs(Ranges[2], 0.f, 0.1f));

	Ranges = Compute(Bar, { 0.f, 0.f, 0.3f, 0.2f, 0.f });
	TestTrue(TEXT("Inward on an empty target is empty"), Ranges[2].IsEmpty());
	TestTrue(TEXT("Outward on an empty target starts at 0"), RangeIs(Ranges[3], 0.f, 0.2f));

	// Caps stack in list order.
	const FRules TwoCaps = { Rule(EKind::Fill), Rule(EKind::Cap), Rule(EKind::Cap) };
	Ranges = Compute(TwoCaps, { 1.f, 0.2f, 0.1f });
	TestTrue(TEXT("The first cap is at the end"), RangeIs(Ranges[1], 0.8f, 1.f));
	TestTrue(TEXT("The second cap comes before it"), RangeIs(Ranges[2], 0.7f, 0.8f));
	TestTrue(TEXT("The fill stops at both"), RangeIs(Ranges[0], 0.f, 0.7f));
	Ranges = Compute(TwoCaps, { 1.f, 0.8f, 0.5f });
	TestTrue(TEXT("Caps never pass the start"), RangeIs(Ranges[2], 0.f, 0.2f));
	TestTrue(TEXT("A fill under full caps is empty"), Ranges[0].IsEmpty());

	// A chain: bleed inside poison inside health.
	const FRules Chain = { Rule(EKind::Fill), Rule(EKind::Attached, 0), Rule(EKind::Attached, 1) };
	Ranges = Compute(Chain, { 0.5f, 0.2f, 0.05f });
	TestTrue(TEXT("Attached to an Attached layer"), RangeIs(Ranges[1], 0.3f, 0.5f) && RangeIs(Ranges[2], 0.45f, 0.5f));

	// Values are clamped to the bar.
	Ranges = Compute({ Rule(EKind::Fill) }, { 1.5f });
	TestTrue(TEXT("Above the maximum is the whole bar"), RangeIs(Ranges[0], 0.f, 1.f));
	Ranges = Compute({ Rule(EKind::Fill) }, { -1.f });
	TestTrue(TEXT("Below 0 is empty"), Ranges[0].IsEmpty());

	// Targets that are missing or not allowed draw nothing.
	const FRules Broken = {
		Rule(EKind::Attached, INDEX_NONE),
		Rule(EKind::Attached, 2),
		Rule(EKind::Fill),
		Rule(EKind::Trail, 4),
		Rule(EKind::Cap),
		Rule(EKind::Attached, 4) };
	Ranges = Compute(Broken, { 0.2f, 0.2f, 0.5f, 0.9f, 0.1f, 0.2f });
	TestTrue(TEXT("Attached without a target"), Ranges[0].IsEmpty());
	TestTrue(TEXT("Attached to a layer later in the list"), Ranges[1].IsEmpty());
	TestTrue(TEXT("Trail on a cap"), Ranges[3].IsEmpty());
	TestTrue(TEXT("Attached to a cap"), Ranges[5].IsEmpty());
	TestTrue(TEXT("The fill is unaffected"), RangeIs(Ranges[2], 0.f, 0.5f));

	Ranges = Compute({ Rule(EKind::Fill), Rule(EKind::Fill) }, { 0.5f });
	TestTrue(TEXT("A layer without a value is empty"), Ranges[1].IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayeredBarOwnShapeTest, "PrismUI.LayeredBar.OwnShape", PrismTests::Flags)
bool FPrismLayeredBarOwnShapeTest::RunTest(const FString& Parameters)
{
	using FPieces = TArray<FPrismProgressPiece, TInlineAllocator<16>>;
	const auto PieceIs = [](const FPrismProgressPiece& Piece, float X, float Width)
	{
		return FMath::IsNearlyEqual(Piece.Position.X, X, 0.001f) && FMath::IsNearlyEqual(Piece.Size.X, Width, 0.001f)
			&& Piece.SegmentPosition.Equals(Piece.Position) && Piece.SegmentSize.Equals(Piece.Size);
	};

	FPrismProgressLayout Layout;
	const FVector2f Bar(100.f, 8.f);
	FPieces Pieces;

	// A layer in the middle of a plain bar loses half the gap at both ends.
	SPrismLayeredBar::ComputeOwnShapePieces(Layout, Bar, { 0.6f, 0.8f }, 4.f, Pieces);
	TestTrue(TEXT("Middle: gap at both ends"), Pieces.Num() == 1 && PieceIs(Pieces[0], 62.f, 16.f));

	SPrismLayeredBar::ComputeOwnShapePieces(Layout, Bar, { 0.f, 0.6f }, 4.f, Pieces);
	TestTrue(TEXT("From the start: no gap at the bar's end"), Pieces.Num() == 1 && PieceIs(Pieces[0], 0.f, 58.f));

	SPrismLayeredBar::ComputeOwnShapePieces(Layout, Bar, { 0.8f, 1.f }, 4.f, Pieces);
	TestTrue(TEXT("To the end: no gap at the bar's end"), Pieces.Num() == 1 && PieceIs(Pieces[0], 82.f, 18.f));

	SPrismLayeredBar::ComputeOwnShapePieces(Layout, Bar, { 0.5f, 0.53f }, 4.f, Pieces);
	TestEqual(TEXT("A range the gap uses up is not drawn"), Pieces.Num(), 0);

	Layout.Direction = EPrismProgressDirection::RightToLeft;
	SPrismLayeredBar::ComputeOwnShapePieces(Layout, Bar, { 0.f, 0.6f }, 4.f, Pieces);
	TestTrue(TEXT("Reversed: the bar's end is on the right"), Pieces.Num() == 1 && PieceIs(Pieces[0], 42.f, 58.f));

	// Segments: the ends of each segment take no gap; the range's ends inside a segment do.
	Layout.Direction = EPrismProgressDirection::LeftToRight;
	Layout.Segments = 2;
	Layout.SegmentGap = 0.f;
	SPrismLayeredBar::ComputeOwnShapePieces(Layout, Bar, { 0.25f, 0.75f }, 4.f, Pieces);
	TestTrue(TEXT("Two cut segments"), Pieces.Num() == 2 && PieceIs(Pieces[0], 27.f, 23.f) && PieceIs(Pieces[1], 50.f, 23.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayeredBarIconsPulseTest, "PrismUI.LayeredBar.IconsAndPulse", PrismTests::Flags)
bool FPrismLayeredBarIconsPulseTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayeredBarTestsPrivate;

	// An icon is centred on its range and kept on the bar.
	FPrismProgressLayout Layout;
	const FVector2f Plain(100.f, 8.f);
	float Center = 0.f;
	TestTrue(TEXT("Centred on the range"), SPrismLayeredBar::ComputeIconCenter(Layout, Plain, { 0.2f, 0.6f }, 16.f, Center) && FMath::IsNearlyEqual(Center, 40.f, 0.001f));
	TestTrue(TEXT("Kept on the bar at its start"), SPrismLayeredBar::ComputeIconCenter(Layout, Plain, { 0.f, 0.05f }, 16.f, Center) && FMath::IsNearlyEqual(Center, 8.f, 0.001f));
	TestFalse(TEXT("No range, no icon"), SPrismLayeredBar::ComputeIconCenter(Layout, Plain, FPrismBarRange(), 16.f, Center));
	Layout.Direction = EPrismProgressDirection::RightToLeft;
	TestTrue(TEXT("Follows the direction"), SPrismLayeredBar::ComputeIconCenter(Layout, Plain, { 0.f, 0.2f }, 16.f, Center) && FMath::IsNearlyEqual(Center, 90.f, 0.001f));

	// Icons above and below make room for themselves; inside ones do not.
	TArray<FPrismBarLayerSetup> Setups;
	Setups.AddDefaulted(3);
	Setups[0].bHasIcon = true;
	Setups[0].Icon.ImageSize = FVector2D(16.0, 16.0);
	Setups[0].IconPlacement = EPrismBarIconPlacement::Above;
	Setups[1].bHasIcon = true;
	Setups[1].Icon.ImageSize = FVector2D(20.0, 20.0);
	Setups[1].IconPlacement = EPrismBarIconPlacement::Inside;

	const TSharedRef<SPrismLayeredBar> Bar = SNew(SPrismLayeredBar);
	FPrismProgressLayout BarLayout;
	BarLayout.Thickness = 8.f;
	BarLayout.Length = 200.f;
	Bar->SetLayout(BarLayout);
	Bar->SetIconSpacing(4.f);
	Bar->SetLayers(Setups);
	Bar->SlatePrepass(1.f);
	TestTrue(TEXT("Room above: icon and spacing"), Bar->GetDesiredSize().Equals(FVector2D(200.0, 28.0), 0.01f));

	Setups[1].IconPlacement = EPrismBarIconPlacement::Below;
	Bar->SetLayers(Setups);
	Bar->SlatePrepass(1.f);
	TestTrue(TEXT("Room below too"), Bar->GetDesiredSize().Equals(FVector2D(200.0, 52.0), 0.01f));

	// A pulse runs only while its layer shows.
	Setups[2].bPulse = true;
	Setups[2].PulseMinOpacity = 0.4f;
	Setups[2].PulsePeriod = 1.f;
	Bar->SetLayers(Setups);
	TestFalse(TEXT("An empty pulsing layer needs no timer"), Bar->IsAnimating());
	Bar->SetLayerValue(2, 0.5f);
	TestTrue(TEXT("A visible pulsing layer keeps the timer"), Bar->IsAnimating());
	TestEqual(TEXT("The pulse starts at full opacity"), Bar->GetPulseOpacity(2), 1.f, 0.001f);
	Bar->AdvanceTime(0.5f);
	TestEqual(TEXT("Half a period: lowest opacity"), Bar->GetPulseOpacity(2), 0.4f, 0.001f);
	Bar->AdvanceTime(0.5f);
	TestEqual(TEXT("A whole period: full again"), Bar->GetPulseOpacity(2), 1.f, 0.001f);
	TestEqual(TEXT("A layer without a pulse is not faded"), Bar->GetPulseOpacity(0), 1.f, 0.001f);

	Bar->SetLayerValue(2, 0.f);
	TestFalse(TEXT("Hidden again: the timer can stop"), Bar->IsAnimating());
	Bar->AdvanceTime(0.25f);
	TestEqual(TEXT("The pulse does not run while hidden"), Bar->GetPulseOpacity(2), 1.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayeredBarMarkersTest, "PrismUI.LayeredBar.Markers", PrismTests::Flags)
bool FPrismLayeredBarMarkersTest::RunTest(const FString& Parameters)
{
	using FShares = TArray<float, TInlineAllocator<32>>;
	const auto SharesAre = [](const FShares& Shares, std::initializer_list<float> Expected)
	{
		if (Shares.Num() != static_cast<int32>(Expected.size()))
		{
			return false;
		}
		int32 Index = 0;
		for (const float Value : Expected)
		{
			if (!FMath::IsNearlyEqual(Shares[Index++], Value, 0.0001f))
			{
				return false;
			}
		}
		return true;
	};

	// Ticks: every interval, never at the bar's ends.
	FShares Shares;
	SPrismLayeredBar::ComputeTickShares(0.25f, Shares);
	TestTrue(TEXT("Quarters: three ticks"), SharesAre(Shares, { 0.25f, 0.5f, 0.75f }));
	SPrismLayeredBar::ComputeTickShares(0.3f, Shares);
	TestTrue(TEXT("An interval that does not divide the bar"), SharesAre(Shares, { 0.3f, 0.6f, 0.9f }));
	SPrismLayeredBar::ComputeTickShares(0.f, Shares);
	TestEqual(TEXT("Interval 0: no ticks"), Shares.Num(), 0);
	SPrismLayeredBar::ComputeTickShares(1.f, Shares);
	TestEqual(TEXT("Interval of the whole bar: no ticks"), Shares.Num(), 0);
	SPrismLayeredBar::ComputeTickShares(0.0001f, Shares);
	TestEqual(TEXT("A tiny interval is capped"), Shares.Num(), SPrismLayeredBar::MaxTicks);

	// Where a share lies on the bar.
	FPrismProgressLayout Layout;
	float Position = 0.f;
	TestTrue(TEXT("A quarter of a 100 px bar"), SPrismLayeredBar::ComputeMarkerPosition(Layout, FVector2f(100.f, 8.f), 0.25f, Position) && FMath::IsNearlyEqual(Position, 25.f, 0.001f));
	TestFalse(TEXT("0 is hidden"), SPrismLayeredBar::ComputeMarkerPosition(Layout, FVector2f(100.f, 8.f), 0.f, Position));
	TestFalse(TEXT("Past the end is hidden"), SPrismLayeredBar::ComputeMarkerPosition(Layout, FVector2f(100.f, 8.f), 1.1f, Position));
	Layout.Direction = EPrismProgressDirection::RightToLeft;
	TestTrue(TEXT("Reversed: measured from the right"), SPrismLayeredBar::ComputeMarkerPosition(Layout, FVector2f(100.f, 8.f), 0.25f, Position) && FMath::IsNearlyEqual(Position, 75.f, 0.001f));
	Layout.Direction = EPrismProgressDirection::LeftToRight;
	Layout.Segments = 2;
	Layout.SegmentGap = 4.f;
	TestTrue(TEXT("Segments: inside the second one"), SPrismLayeredBar::ComputeMarkerPosition(Layout, FVector2f(104.f, 8.f), 0.75f, Position) && FMath::IsNearlyEqual(Position, 79.f, 0.001f));
	TestTrue(TEXT("Segments: a boundary is the end of the first"), SPrismLayeredBar::ComputeMarkerPosition(Layout, FVector2f(104.f, 8.f), 0.5f, Position) && FMath::IsNearlyEqual(Position, 50.f, 0.001f));

	// The widget measures marker values against Max.
	UPrismLayeredBarStyle* Style = NewObject<UPrismLayeredBarStyle>(GetTransientPackage());
	Style->Look.TickInterval = 25.f;
	Style->Look.Markers.AddDefaulted_GetRef().Name = TEXT("Cost");
	UPrismLayeredBar* Widget = NewObject<UPrismLayeredBar>(GetTransientPackage());
	{
		Widget->TakeWidget();
		const TSharedPtr<SPrismLayeredBar> Bar = Widget->GetSlateLayeredBar();
		Widget->SetStyle(Style);
		Widget->SetMarkerValue(TEXT("Cost"), 30.f);
		TestEqual(TEXT("A marker in game units"), Bar->GetMarkerValue(0), 0.3f, 0.0001f);
		Widget->SetMax(200.f);
		TestEqual(TEXT("A new Max moves the marker"), Bar->GetMarkerValue(0), 0.15f, 0.0001f);
		TestEqual(TEXT("The widget keeps the value in game units"), Widget->GetMarkerValue(TEXT("Cost")), 30.f, 0.0001f);

		AddExpectedError(TEXT("Result=NoSuchMarker"), EAutomationExpectedErrorFlags::Contains, 1);
		Widget->SetMarkerValue(TEXT("Threshold"), 10.f);
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayeredBarSlateTest, "PrismUI.LayeredBar.Slate", PrismTests::Flags)
bool FPrismLayeredBarSlateTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayeredBarTestsPrivate;

	// Health with a damage trail that waits 0.5 s, then catches up at half the bar per second.
	TArray<FPrismBarLayerSetup> Setups;
	Setups.AddDefaulted(2);
	Setups[0].Rule = Rule(EPrismBarLayerKind::Fill);
	Setups[1].Rule = Rule(EPrismBarLayerKind::Trail, 0);
	Setups[1].TrailDelay = 0.5f;
	Setups[1].TrailSpeed = 0.5f;

	const TSharedRef<SPrismLayeredBar> Bar = SNew(SPrismLayeredBar);
	Bar->SetLayers(Setups);
	TestEqual(TEXT("Two layers"), Bar->GetNumLayers(), 2);

	Bar->SetLayerValue(0, 0.8f);
	Bar->SnapTrails();
	TestFalse(TEXT("At rest nothing animates"), Bar->IsAnimating());
	TestTrue(TEXT("A snapped trail shows nothing"), Bar->GetRanges()[1].IsEmpty());

	// A hit: the trail stays where health was.
	Bar->SetLayerValue(0, 0.5f);
	TestTrue(TEXT("A hit shows the trail"), RangeIs(Bar->GetRanges()[1], 0.5f, 0.8f));
	TestTrue(TEXT("The trail needs the timer"), Bar->IsAnimating());
	Bar->AdvanceTime(0.3f);
	TestEqual(TEXT("The trail waits"), Bar->GetDisplayedValue(1), 0.8f, 0.0001f);
	Bar->AdvanceTime(0.3f);
	TestEqual(TEXT("After the wait it moves for the time left"), Bar->GetDisplayedValue(1), 0.75f, 0.0001f);

	// A second hit restarts the wait.
	Bar->SetLayerValue(0, 0.4f);
	Bar->AdvanceTime(0.4f);
	TestEqual(TEXT("A new hit waits again"), Bar->GetDisplayedValue(1), 0.75f, 0.0001f);
	Bar->AdvanceTime(10.f);
	TestEqual(TEXT("The trail ends on its target"), Bar->GetDisplayedValue(1), 0.4f, 0.0001f);
	TestFalse(TEXT("Then the timer stops"), Bar->IsAnimating());

	// Healing: the trail is simply at the new end.
	Bar->SetLayerValue(0, 0.9f);
	TestTrue(TEXT("Growing shows no trail"), Bar->GetRanges()[1].IsEmpty() && !Bar->IsAnimating());
	TestEqual(TEXT("The trail is at the new end"), Bar->GetDisplayedValue(1), 0.9f, 0.0001f);

	// An animated hit: the wait starts when health stops falling.
	FPrismResolvedTransition Linear;
	Linear.Duration = 0.2f;
	Linear.Curve = FPrismEasingCurve(EPrismEasing::Linear);
	Bar->SetLayerValue(0, 0.5f, Linear);
	Bar->AdvanceTime(0.1f);
	TestEqual(TEXT("Health falls"), Bar->GetDisplayedValue(0), 0.7f, 0.001f);
	TestTrue(TEXT("The trail covers the fall so far"), RangeIs(Bar->GetRanges()[1], 0.7f, 0.9f));
	Bar->AdvanceTime(0.1f);
	Bar->AdvanceTime(0.4f);
	TestEqual(TEXT("The wait counts from the end of the fall"), Bar->GetDisplayedValue(1), 0.9f, 0.0001f);
	Bar->AdvanceTime(0.2f);
	TestEqual(TEXT("...then the trail moves"), Bar->GetDisplayedValue(1), 0.85f, 0.001f);

	Bar->SetLayerValue(1, 0.1f);
	TestEqual(TEXT("A trail takes no value"), Bar->GetDisplayedValue(1), 0.85f, 0.001f);

	// Setting the same layers again keeps values and a running trail.
	Bar->SetLayers(Setups);
	TestTrue(TEXT("Values survive a style refresh"), FMath::IsNearlyEqual(Bar->GetDisplayedValue(0), 0.5f) && FMath::IsNearlyEqual(Bar->GetDisplayedValue(1), 0.85f, 0.001f));

	// Thickness and length are the size the bar asks for, on the axis the direction gives them.
	FPrismProgressLayout Layout;
	Layout.Thickness = 10.f;
	Layout.Length = 240.f;
	Layout.Direction = EPrismProgressDirection::BottomToTop;
	Bar->SetLayout(Layout);
	Bar->SlatePrepass(1.f);
	TestTrue(TEXT("Vertical: thickness by length"), Bar->GetDesiredSize().Equals(FVector2D(10.0, 240.0), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismLayeredBarWidgetTest, "PrismUI.Widgets.LayeredBar", PrismTests::Flags)
bool FPrismLayeredBarWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismLayeredBarTestsPrivate;

	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	// Health out of 200 with poison inside it, a hunger cap and a damage trail, as a style asset.
	UPrismLayeredBarStyle* Style = NewObject<UPrismLayeredBarStyle>(GetTransientPackage());
	TArray<FPrismBarLayer>& Layers = Style->Look.Layers;
	Layers.Reset();
	const auto AddLayer = [&Layers](const TCHAR* Name, EPrismBarLayerKind Kind, const TCHAR* Target = TEXT(""))
	{
		FPrismBarLayer& Layer = Layers.AddDefaulted_GetRef();
		Layer.Name = Name;
		Layer.Kind = Kind;
		Layer.Target = Target;
	};
	AddLayer(TEXT("Damage"), EPrismBarLayerKind::Trail, TEXT("Health"));
	AddLayer(TEXT("Health"), EPrismBarLayerKind::Fill);
	AddLayer(TEXT("Poison"), EPrismBarLayerKind::Attached, TEXT("Health"));
	AddLayer(TEXT("Hunger"), EPrismBarLayerKind::Cap);

	UPrismLayeredBar* Widget = NewObject<UPrismLayeredBar>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismLayeredBar> Bar = Widget->GetSlateLayeredBar();
		if (!TestTrue(TEXT("The widget has a Slate layered bar"), Bar.IsValid()))
		{
			return false;
		}
		TestEqual(TEXT("The bar registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);
		TestEqual(TEXT("The default look has one layer"), Bar->GetNumLayers(), 1);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Default size"), Slate->GetDesiredSize().Equals(FVector2D(200.0, 8.0), 0.01f));

		Widget->SetStyle(Style);
		Widget->SetMax(200.f);
		TestEqual(TEXT("A style asset brings its layers"), Bar->GetNumLayers(), 4);

		Widget->SetLayerValue(TEXT("Health"), 180.f, /*bAnimate*/ false);
		Widget->SetLayerValue(TEXT("Poison"), 30.f, /*bAnimate*/ false);
		Widget->SetLayerValue(TEXT("Hunger"), 40.f, /*bAnimate*/ false);
		Bar->SnapTrails();
		TestEqual(TEXT("Values are kept in game units"), Widget->GetLayerValue(TEXT("Health")), 180.f, 0.0001f);
		TestTrue(TEXT("Health stops at the hunger cap"), RangeIs(Bar->GetRanges()[1], 0.f, 0.8f));
		TestTrue(TEXT("Poison is the last 30 of what health shows"), RangeIs(Bar->GetRanges()[2], 0.65f, 0.8f));
		TestTrue(TEXT("Hunger takes 40 off the end"), RangeIs(Bar->GetRanges()[3], 0.8f, 1.f));

		Widget->SetLayerValue(TEXT("Health"), 100.f);
		TestTrue(TEXT("SetLayerValue animates with the layer's transition"), Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetTargetValue(1), 0.5f));
		// The first step ends the fall, which starts the trail's wait; the second lets the trail catch up.
		Bar->AdvanceTime(10.f);
		Bar->AdvanceTime(10.f);
		TestTrue(TEXT("Health ends on the value"), FMath::IsNearlyEqual(Bar->GetDisplayedValue(1), 0.5f) && !Bar->IsAnimating());
		TestTrue(TEXT("The trail followed it"), Bar->GetRanges()[0].IsEmpty());

		Widget->SetMax(100.f);
		TestTrue(TEXT("A new maximum rescales at once"), FMath::IsNearlyEqual(Bar->GetDisplayedValue(1), 1.f) && FMath::IsNearlyEqual(Bar->GetDisplayedValue(3), 0.4f));

		Widget->SetDirection(EPrismProgressDirection::BottomToTop);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A vertical bar swaps its size"), Slate->GetDesiredSize().Equals(FVector2D(8.0, 200.0), 0.01f));

		AddExpectedError(TEXT("Result=NoSuchLayer"), EAutomationExpectedErrorFlags::Contains, 1);
		Widget->SetLayerValue(TEXT("Mana"), 10.f);
		TestEqual(TEXT("An unknown layer is kept for a later style"), Widget->GetLayerValue(TEXT("Mana")), 10.f, 0.0001f);
	}
	Widget->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the bar"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

#endif
