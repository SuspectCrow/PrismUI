#include "Slate/SPrismSpinner.h"
#include "Tests/PrismTextDrawTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSpinnerDrawTestsPrivate
{
	using namespace PrismTextDrawTests;

	/** Draws a shown spinner (white piece, white track, so the whole path shows) at 1 pixel per unit. */
	bool DrawSpinner(FAutomationTestBase& Test, const FPrismSpinnerParams& InParams, FIntPoint& OutSize, TArray<FLinearColor>& OutPixels)
	{
		FPrismSpinnerParams Params = InParams;
		Params.Color = FLinearColor::White;
		Params.TrackColor = FLinearColor::White;
		const TSharedRef<SPrismSpinner> Spinner = SNew(SPrismSpinner);
		Spinner->SetParams(Params);
		Spinner->SetActiveImmediate(true);
		return Test.TestTrue(TEXT("The spinner draws"), Draw(Spinner, 1.f, OutSize, OutPixels));
	}

	float AlphaAt(const TArray<FLinearColor>& Pixels, const FIntPoint& Size, int32 X, int32 Y)
	{
		return Pixels[Y * Size.X + X].A;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSpinnerDrawTest, "PrismUI.Loading.SpinnerDraw", PrismSpinnerDrawTestsPrivate::DrawFlags)
bool FPrismSpinnerDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismSpinnerDrawTestsPrivate;

	FIntPoint Size;
	TArray<FLinearColor> Pixels;

	// Ring 32, line 4: the line covers 0..4 from each edge. Every side shows, the middle is clear.
	FPrismSpinnerParams Ring;
	Ring.Size = 32.f;
	Ring.Thickness = 4.f;
	if (DrawSpinner(*this, Ring, Size, Pixels))
	{
		TestTrue(TEXT("Ring: 32 x 32 pixels"), Size == FIntPoint(32, 32));
		TestTrue(FString::Printf(TEXT("Ring: the line shows on all four sides (top %.2f right %.2f bottom %.2f left %.2f)"),
				AlphaAt(Pixels, Size, 16, 2), AlphaAt(Pixels, Size, 29, 16), AlphaAt(Pixels, Size, 16, 29), AlphaAt(Pixels, Size, 2, 16)),
			AlphaAt(Pixels, Size, 16, 2) > 0.9f && AlphaAt(Pixels, Size, 29, 16) > 0.9f && AlphaAt(Pixels, Size, 16, 29) > 0.9f && AlphaAt(Pixels, Size, 2, 16) > 0.9f);
		TestTrue(TEXT("Ring: the middle and the corners are clear"), AlphaAt(Pixels, Size, 16, 16) < 0.01f && AlphaAt(Pixels, Size, 0, 0) < 0.01f);
	}

	// Outline rectangle 80 x 40, line 4, sharp corners.
	FPrismSpinnerParams Outline;
	Outline.Kind = EPrismSpinnerKind::Outline;
	Outline.Size = 80.f;
	Outline.Height = 40.f;
	Outline.Thickness = 4.f;
	Outline.CornerRadius = 0.f;
	if (DrawSpinner(*this, Outline, Size, Pixels))
	{
		TestTrue(TEXT("Outline: 80 x 40 pixels"), Size == FIntPoint(80, 40));
		TestTrue(TEXT("Outline: the top and bottom lines show"), AlphaAt(Pixels, Size, 40, 1) > 0.9f && AlphaAt(Pixels, Size, 40, 38) > 0.9f);
		TestTrue(TEXT("Outline: the left and right lines show"), AlphaAt(Pixels, Size, 1, 20) > 0.9f && AlphaAt(Pixels, Size, 78, 20) > 0.9f);
		TestTrue(TEXT("Outline: sharp corners are filled"), AlphaAt(Pixels, Size, 1, 1) > 0.9f);
		TestTrue(TEXT("Outline: inside the line is clear"), AlphaAt(Pixels, Size, 40, 20) < 0.01f && AlphaAt(Pixels, Size, 6, 20) < 0.01f);
	}

	// Bar 100 x 6 with round caps: the bar fills its row, its rounded ends leave the corners clear.
	FPrismSpinnerParams Bar;
	Bar.Kind = EPrismSpinnerKind::Bar;
	Bar.BarLength = 100.f;
	Bar.Thickness = 6.f;
	Bar.bRoundCaps = true;
	if (DrawSpinner(*this, Bar, Size, Pixels))
	{
		TestTrue(TEXT("Bar: 100 x 6 pixels"), Size == FIntPoint(100, 6));
		const int32 Covered = Width(Row(Pixels, Size, 3));
		TestTrue(FString::Printf(TEXT("Bar: the middle row is covered end to end (%d of 100)"), Covered), Covered >= 98);
		TestTrue(TEXT("Bar: round ends leave the corners clear"), AlphaAt(Pixels, Size, 0, 0) < 0.3f && AlphaAt(Pixels, Size, 99, 5) < 0.3f);
	}
	return true;
}

#endif
