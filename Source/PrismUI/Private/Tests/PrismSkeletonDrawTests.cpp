#include "Misc/App.h"
#include "Slate/SPrismSkeleton.h"
#include "Tests/PrismTextDrawTestCommon.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSkeletonDrawTest, "PrismUI.Loading.SkeletonDraw", PrismTextDrawTests::DrawFlags)
bool FPrismSkeletonDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismTextDrawTests;

	// A red 200 x 20 block with a white light 100 wide.
	FPrismSkeletonParams Params;
	Params.Color = FLinearColor::Red;
	Params.HighlightColor = FLinearColor::White;
	Params.CornerRadii = FVector4f(6.f, 6.f, 6.f, 6.f);
	Params.ShimmerWidth = 100.f;
	Params.CycleTime = 1.f;
	const TSharedRef<SPrismSkeleton> Skeleton = SNew(SPrismSkeleton);
	Skeleton->SetMinSize(FVector2D(200.0, 20.0));
	Skeleton->SetParams(Params);
	Skeleton->SetActive(true);

	// The light crosses a 200 wide window and its own width (300) in one cycle: half way, its centre is at 100.
	const double SavedTime = FApp::GetCurrentTime();
	FApp::SetCurrentTime(1000.5);
	FIntPoint Size;
	TArray<FLinearColor> Pixels;
	const bool bDrawn = Draw(Skeleton, 1.f, Size, Pixels);
	FApp::SetCurrentTime(SavedTime);
	if (!TestTrue(TEXT("The skeleton draws"), bDrawn))
	{
		return false;
	}

	const auto At = [&Pixels, &Size](int32 X, int32 Y) { return Pixels[Y * Size.X + X]; };
	const FLinearColor Middle = At(100, 10);
	const FLinearColor Side = At(10, 10);
	TestTrue(FString::Printf(TEXT("Under the light's centre the block is white (%.2f %.2f %.2f %.2f)"), Middle.R, Middle.G, Middle.B, Middle.A),
		Middle.A > 0.99f && Middle.G > 0.95f && Middle.B > 0.95f);
	TestTrue(FString::Printf(TEXT("Away from the light it is the block's red (%.2f %.2f %.2f %.2f)"), Side.R, Side.G, Side.B, Side.A),
		Side.A > 0.99f && Side.R > 0.95f && Side.G < 0.05f);
	const FLinearColor Halfway = At(75, 10);
	TestTrue(FString::Printf(TEXT("Half way into the light it is between the two (green %.2f)"), Halfway.G), Halfway.G > 0.1f && Halfway.G < 0.9f);
	TestTrue(FString::Printf(TEXT("The rounded corner stays clear under the light too (%.2f)"), At(0, 0).A), At(0, 0).A < 0.2f);
	TestTrue(TEXT("The corner under the light's centre row stays rounded at the edge"), At(100, 0).A > 0.5f);
	return true;
}

#endif
