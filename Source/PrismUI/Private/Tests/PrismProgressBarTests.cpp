#include "Core/PrismMotion.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/SPrismProgressBar.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismProgressBar.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismProgressBarTestsPrivate
{
	using FPieces = TArray<FPrismProgressPiece, TInlineAllocator<16>>;

	bool PieceIs(const FPrismProgressPiece& Piece, FVector2f Position, FVector2f Size, bool bFull)
	{
		return Piece.Position.Equals(Position, 0.01f) && Piece.Size.Equals(Size, 0.01f) && Piece.bFull == bFull;
	}

	FPrismProgressLayout MakeLayout(EPrismProgressDirection Direction, int32 Segments = 1, float Gap = 0.f)
	{
		FPrismProgressLayout Layout;
		Layout.Direction = Direction;
		Layout.Segments = Segments;
		Layout.SegmentGap = Gap;
		return Layout;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProgressPiecesTest, "PrismUI.ProgressBar.Pieces", PrismTests::Flags)
bool FPrismProgressPiecesTest::RunTest(const FString& Parameters)
{
	using namespace PrismProgressBarTestsPrivate;

	FPieces Pieces;
	const FVector2f Horizontal(200.f, 8.f);
	const FVector2f Vertical(8.f, 200.f);
	const FMargin NoPadding(0.f);

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight), Horizontal, 0.f, 0.5f, NoPadding, Pieces);
	TestTrue(TEXT("Left to right: half a bar from the left"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(0.f, 0.f), FVector2f(100.f, 8.f), false));

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::RightToLeft), Horizontal, 0.f, 0.5f, NoPadding, Pieces);
	TestTrue(TEXT("Right to left: half a bar from the right"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(100.f, 0.f), FVector2f(100.f, 8.f), false));

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::BottomToTop), Vertical, 0.f, 0.25f, NoPadding, Pieces);
	TestTrue(TEXT("Bottom to top: a quarter at the bottom"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(0.f, 150.f), FVector2f(8.f, 50.f), false));

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::TopToBottom), Vertical, 0.f, 0.25f, NoPadding, Pieces);
	TestTrue(TEXT("Top to bottom: a quarter at the top"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(0.f, 0.f), FVector2f(8.f, 50.f), false));

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight), Horizontal, 0.f, 1.f, NoPadding, Pieces);
	TestTrue(TEXT("A complete bar is one full piece"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(0.f, 0.f), Horizontal, true));

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight), Horizontal, 0.f, 0.f, NoPadding, Pieces);
	TestEqual(TEXT("An empty range draws nothing"), Pieces.Num(), 0);

	// A range that does not start at 0 (the marquee).
	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight), Horizontal, 0.25f, 0.5f, NoPadding, Pieces);
	TestTrue(TEXT("A range in the middle"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(50.f, 0.f), FVector2f(50.f, 8.f), false));

	// Padding shrinks the fill on every side; the value still maps to the padded length.
	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight), Horizontal, 0.f, 0.5f, FMargin(2.f), Pieces);
	TestTrue(TEXT("Padding insets the fill"), Pieces.Num() == 1 && PieceIs(Pieces[0], FVector2f(2.f, 2.f), FVector2f(98.f, 4.f), false));

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight), Horizontal, 0.f, 1.f, FMargin(0.f, 5.f), Pieces);
	TestEqual(TEXT("Padding larger than the bar draws nothing"), Pieces.Num(), 0);

	// Four segments of 50 with gaps of 4: 62.5 % is two full segments and half of the third.
	const FVector2f Segmented(212.f, 8.f);
	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight, 4, 4.f), Segmented, 0.f, 0.625f, NoPadding, Pieces);
	TestEqual(TEXT("Segmented: three pieces"), Pieces.Num(), 3);
	if (Pieces.Num() == 3)
	{
		TestTrue(TEXT("Segmented: first is full"), PieceIs(Pieces[0], FVector2f(0.f, 0.f), FVector2f(50.f, 8.f), true));
		TestTrue(TEXT("Segmented: second is full, after the gap"), PieceIs(Pieces[1], FVector2f(54.f, 0.f), FVector2f(50.f, 8.f), true));
		TestTrue(TEXT("Segmented: third is cut in half"), PieceIs(Pieces[2], FVector2f(108.f, 0.f), FVector2f(25.f, 8.f), false));
	}

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::RightToLeft, 4, 4.f), Segmented, 0.f, 0.625f, NoPadding, Pieces);
	if (TestEqual(TEXT("Segmented, reversed: three pieces"), Pieces.Num(), 3))
	{
		TestTrue(TEXT("Segmented, reversed: first is the rightmost segment"), PieceIs(Pieces[0], FVector2f(162.f, 0.f), FVector2f(50.f, 8.f), true));
		TestTrue(TEXT("Segmented, reversed: the cut piece keeps its right half"), PieceIs(Pieces[2], FVector2f(79.f, 0.f), FVector2f(25.f, 8.f), false));
	}

	PrismBarGeometry::ComputePieces(MakeLayout(EPrismProgressDirection::LeftToRight, 4, 4.f), Segmented, 0.f, 1.f, NoPadding, Pieces);
	TestEqual(TEXT("The track of a segmented bar is one piece per segment"), Pieces.Num(), 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProgressSlateTest, "PrismUI.ProgressBar.Animation", PrismTests::Flags)
bool FPrismProgressSlateTest::RunTest(const FString& Parameters)
{
	FPrismResolvedTransition Linear;
	Linear.Duration = 0.2f;
	Linear.Curve = FPrismEasingCurve(EPrismEasing::Linear);

	const TSharedRef<SPrismProgressBar> Bar = SNew(SPrismProgressBar);

	Bar->SetPercent(0.4f);
	TestTrue(TEXT("Without a transition the value applies at once"), !Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetDisplayedPercent(), 0.4f));

	Bar->SetPercent(0.8f, Linear);
	TestTrue(TEXT("With a transition the bar animates"), Bar->IsAnimating());
	TestEqual(TEXT("Nothing moves until time passes"), Bar->GetDisplayedPercent(), 0.4f, 0.0001f);
	TestEqual(TEXT("The target is known"), Bar->GetTargetPercent(), 0.8f, 0.0001f);

	Bar->AdvanceTime(0.1f);
	TestEqual(TEXT("Half way in time is half way in value"), Bar->GetDisplayedPercent(), 0.6f, 0.001f);

	// A new value mid-way continues from what is shown.
	Bar->SetPercent(0.2f, Linear);
	TestEqual(TEXT("A change mid-way does not jump"), Bar->GetDisplayedPercent(), 0.6f, 0.001f);
	Bar->AdvanceTime(0.1f);
	TestEqual(TEXT("It heads for the new value"), Bar->GetDisplayedPercent(), 0.4f, 0.001f);

	Bar->AdvanceTime(1.f);
	TestTrue(TEXT("The animation ends on the value"), !Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetDisplayedPercent(), 0.2f));

	Bar->SetPercent(0.2f, Linear);
	TestFalse(TEXT("Setting the value it already shows starts nothing"), Bar->IsAnimating());

	Bar->SetPercent(5.f);
	TestEqual(TEXT("Values are clamped"), Bar->GetDisplayedPercent(), 1.f, 0.0001f);

	Bar->SetIndeterminate(true);
	TestTrue(TEXT("Indeterminate keeps animating"), Bar->IsAnimating());
	Bar->AdvanceTime(10.f);
	TestTrue(TEXT("...for as long as it is on"), Bar->IsAnimating());
	Bar->SetIndeterminate(false);
	TestFalse(TEXT("Turning it off stops the animation"), Bar->IsAnimating());

	// Thickness and length are the size the bar asks for, on the axis the direction gives them.
	FPrismProgressLayout Layout;
	Layout.Thickness = 12.f;
	Layout.Length = 300.f;
	Bar->SetLayout(Layout);
	Bar->SlatePrepass(1.f);
	TestTrue(TEXT("Horizontal: length by thickness"), Bar->GetDesiredSize().Equals(FVector2D(300.0, 12.0), 0.01f));

	Layout.Direction = EPrismProgressDirection::BottomToTop;
	Bar->SetLayout(Layout);
	Bar->SlatePrepass(1.f);
	TestTrue(TEXT("Vertical: thickness by length"), Bar->GetDesiredSize().Equals(FVector2D(12.0, 300.0), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismProgressBarWidgetTest, "PrismUI.Widgets.ProgressBar", PrismTests::Flags)
bool FPrismProgressBarWidgetTest::RunTest(const FString& Parameters)
{
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismProgressBar* Widget = NewObject<UPrismProgressBar>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismProgressBar> Bar = Widget->GetSlateProgressBar();
		if (!TestTrue(TEXT("The widget has a Slate progress bar"), Bar.IsValid()))
		{
			return false;
		}
		TestEqual(TEXT("The bar registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);
		TestTrue(TEXT("Building the widget shows the value without animating"), !Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetDisplayedPercent(), 0.5f));

		// The default look: a pill 8 px thick, 200 px long.
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Default size"), Slate->GetDesiredSize().Equals(FVector2D(200.0, 8.0), 0.01f));

		Widget->SetPercent(1.f);
		TestTrue(TEXT("SetPercent animates with the style's transition"), Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetTargetPercent(), 1.f));
		TestEqual(TEXT("The widget reports the new value at once"), Widget->GetPercent(), 1.f, 0.0001f);
		Bar->AdvanceTime(10.f);
		TestTrue(TEXT("The animation ends"), !Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetDisplayedPercent(), 1.f));

		Widget->SetPercent(0.25f, /*bAnimate*/ false);
		TestTrue(TEXT("Without animation the value applies at once"), !Bar->IsAnimating() && FMath::IsNearlyEqual(Bar->GetDisplayedPercent(), 0.25f));

		Widget->SetDirection(EPrismProgressDirection::TopToBottom);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A vertical bar swaps its size"), Slate->GetDesiredSize().Equals(FVector2D(8.0, 200.0), 0.01f));

		// A style asset replaces the widget's own look.
		UPrismProgressBarStyle* Style = NewObject<UPrismProgressBarStyle>(GetTransientPackage());
		Style->Look.Thickness = FPrismScalar(20.f);
		Widget->SetStyle(Style);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A style asset takes over"), Slate->GetDesiredSize().Equals(FVector2D(20.0, 200.0), 0.01f));

		Widget->SetIsIndeterminate(true);
		TestTrue(TEXT("Indeterminate reaches Slate"), Bar->IsAnimating());
		Widget->SetIsIndeterminate(false);
	}
	Widget->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the bar"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

#endif
