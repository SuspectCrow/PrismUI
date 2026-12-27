#include "Input/HittestGrid.h"
#include "Layout/WidgetPath.h"
#include "Rendering/DrawElements.h"
#include "Slate/SPrismSkeleton.h"
#include "Slate/SPrismSpinner.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SVirtualWindow.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * What Prism widgets cost to paint: a screen of them painted frame after frame, off screen and without a renderer.
 *
 * Draws and triangles are exact: every Prism shape is a custom-verts element, and Slate never merges those (UE 5.8,
 * FSlateElementBatcher::AddCustomVerts sets bIsMergable false), so each element is one draw call. Paint time is the
 * game thread's share only, and depends on the machine: compare runs on one machine, before and after a change.
 */
namespace PrismPerfTestsPrivate
{
	constexpr int32 Frames = 120;
	constexpr double FrameTime = 1.0 / 60.0;
	const FVector2D WindowSize(1920.0, 1080.0);

	struct FPaintCost
	{
		double MicrosecondsPerFrame = 0.0;
		int32 Draws = 0;
		int32 Vertices = 0;
		int32 Triangles = 0;
	};

	/** Paints Content for Frames frames with the clock moving, as a screen would; counts are averaged per frame. */
	FPaintCost Measure(const TSharedRef<SWidget>& Content)
	{
		const TSharedRef<SVirtualWindow> Window = SNew(SVirtualWindow).Size(WindowSize);
		Window->SetContent(Content);
		const FGeometry Geometry = FGeometry::MakeRoot(WindowSize, FSlateLayoutTransform());
		const FSlateRect Clip(FVector2f::ZeroVector, FVector2f(WindowSize));
		FHittestGrid Grid;
		Window->SlatePrepass(1.f);

		FPaintCost Cost;
		int64 Draws = 0;
		int64 Vertices = 0;
		int64 Indices = 0;
		double Seconds = 0.0;
		double Time = 100.0;
		for (int32 Frame = 0; Frame < Frames; ++Frame)
		{
			Time += FrameTime;
			FSlateWindowElementList Elements(Window);
			FPaintArgs Args(nullptr, Grid, FVector2D::ZeroVector, Time, static_cast<float>(FrameTime));
			const double Start = FPlatformTime::Seconds();
			Window->Paint(Args, Geometry, Clip, Elements, 0, FWidgetStyle(), true);
			Seconds += FPlatformTime::Seconds() - Start;

			const auto& CustomVerts = Elements.GetUncachedDrawElements().Get<(uint8)EElementType::ET_CustomVerts>();
			Draws += CustomVerts.Num();
			for (const FSlateCustomVertsElement& Element : CustomVerts)
			{
				Vertices += Element.Vertices.Num();
				Indices += Element.Indices.Num();
			}
		}
		Cost.MicrosecondsPerFrame = Seconds * 1.e6 / Frames;
		Cost.Draws = static_cast<int32>(Draws / Frames);
		Cost.Vertices = static_cast<int32>(Vertices / Frames);
		Cost.Triangles = static_cast<int32>(Indices / 3 / Frames);
		return Cost;
	}

	/** Rows as wide as the window: the light is over every block in every frame, the worst case for a shimmer. */
	TSharedRef<SVerticalBox> MakeSkeletons(int32 Count, EPrismSkeletonMotion Motion, bool bActive, bool bWithText)
	{
		const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
		FPrismSkeletonParams Params;
		Params.Motion = Motion;
		Params.CornerRadii = FVector4f(4.f, 4.f, 4.f, 4.f);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const TSharedRef<SPrismSkeleton> Skeleton = SNew(SPrismSkeleton);
			Skeleton->SetParams(Params);
			Skeleton->SetMinSize(FVector2D(400.0, 14.0));
			if (bWithText)
			{
				Skeleton->SetContent(SNew(STextBlock).Text(FText::FromString(TEXT("Player name"))));
			}
			Skeleton->SetActive(bActive);
			Column->AddSlot().AutoHeight().Padding(0.f, 2.f)[Skeleton];
		}
		return Column;
	}

	TSharedRef<SVerticalBox> MakeSpinners(int32 Count, EPrismSpinnerKind Kind)
	{
		const TSharedRef<SVerticalBox> Column = SNew(SVerticalBox);
		FPrismSpinnerParams Params;
		Params.Kind = Kind;
		Params.TrackColor = FLinearColor(1.f, 1.f, 1.f, 0.2f);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const TSharedRef<SPrismSpinner> Spinner = SNew(SPrismSpinner);
			Spinner->SetParams(Params);
			Spinner->SetActiveImmediate(true);
			Column->AddSlot().AutoHeight()[Spinner];
		}
		return Column;
	}

	void Report(FAutomationTestBase& Test, const TCHAR* Name, const FPaintCost& Cost, int32 Count)
	{
		const FString Line = FString::Printf(TEXT("[PrismPerf] %s: %.1f us/frame (%.2f us each), %d draws, %d vertices, %d triangles"),
			Name, Cost.MicrosecondsPerFrame, Cost.MicrosecondsPerFrame / FMath::Max(Count, 1), Cost.Draws, Cost.Vertices, Cost.Triangles);
		Test.AddInfo(Line);
		UE_LOG(LogTemp, Display, TEXT("%s"), *Line);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPerfSkeletonsTest, "PrismUI.Perf.Skeletons", PrismTests::Flags)
bool FPrismPerfSkeletonsTest::RunTest(const FString& Parameters)
{
	using namespace PrismPerfTestsPrivate;
	constexpr int32 Count = 50;

	const FPaintCost Off = Measure(MakeSkeletons(Count, EPrismSkeletonMotion::Shimmer, false, false));
	Report(*this, TEXT("50 skeletons, inactive"), Off, Count);
	TestEqual(TEXT("An inactive skeleton draws nothing"), Off.Draws, 0);

	const FPaintCost Still = Measure(MakeSkeletons(Count, EPrismSkeletonMotion::None, true, false));
	Report(*this, TEXT("50 skeletons, no motion"), Still, Count);
	const FPaintCost Pulse = Measure(MakeSkeletons(Count, EPrismSkeletonMotion::Pulse, true, false));
	Report(*this, TEXT("50 skeletons, pulse"), Pulse, Count);
	const FPaintCost Shimmer = Measure(MakeSkeletons(Count, EPrismSkeletonMotion::Shimmer, true, false));
	Report(*this, TEXT("50 skeletons, shimmer"), Shimmer, Count);
	const FPaintCost Text = Measure(MakeSkeletons(Count, EPrismSkeletonMotion::Shimmer, true, true));
	Report(*this, TEXT("50 skeletons over text, shimmer"), Text, Count);

	TestEqual(TEXT("Every active skeleton is one draw call"), Still.Draws, Count);
	TestEqual(TEXT("A shimmering skeleton draws its light in the same call as its block"), Shimmer.Draws, Count);
	TestEqual(TEXT("Over text it is still one call each (the hidden text draws nothing)"), Text.Draws, Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPerfSpinnersTest, "PrismUI.Perf.Spinners", PrismTests::Flags)
bool FPrismPerfSpinnersTest::RunTest(const FString& Parameters)
{
	using namespace PrismPerfTestsPrivate;
	constexpr int32 Count = 20;

	const FPaintCost Rings = Measure(MakeSpinners(Count, EPrismSpinnerKind::Ring));
	Report(*this, TEXT("20 ring spinners"), Rings, Count);
	TestEqual(TEXT("A ring is one draw call: its track and its piece in one element"), Rings.Draws, Count);
	const FPaintCost DotSpinners = Measure(MakeSpinners(Count, EPrismSpinnerKind::Dots));
	Report(*this, TEXT("20 dots spinners"), DotSpinners, Count);
	TestEqual(TEXT("A dots spinner is one draw call: all its dots in one element"), DotSpinners.Draws, Count);
	return true;
}

#endif
