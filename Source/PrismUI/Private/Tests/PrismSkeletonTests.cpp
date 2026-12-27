#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Rendering/PrismShapeDesc.h"
#include "Slate/SPrismSkeleton.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestListEntry.h"
#include "UObject/Package.h"
#include "Widgets/PrismSkeleton.h"
#include "Widgets/PrismSpinner.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSkeletonTestsPrivate
{
	using FStops = TArray<FPrismPaintStop, TInlineAllocator<4>>;

	bool StopIs(const FPrismPaintStop& Stop, float Position, float Alpha)
	{
		return FMath::IsNearlyEqual(Stop.Position, Position, 0.001f) && FMath::IsNearlyEqual(Stop.Color.A, Alpha, 0.001f);
	}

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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSkeletonRulesTest, "PrismUI.Loading.SkeletonRules", PrismTests::Flags)
bool FPrismSkeletonRulesTest::RunTest(const FString& Parameters)
{
	using namespace PrismSkeletonTestsPrivate;

	// Pulse: a breath from rest to the highlight and back.
	TestEqual(TEXT("Pulse starts at rest"), PrismSkeleton::PulseAmount(0.0, 2.f), 0.f, 0.001f);
	TestEqual(TEXT("Pulse peaks half way"), PrismSkeleton::PulseAmount(1.0, 2.f), 1.f, 0.001f);
	TestEqual(TEXT("Pulse is back at rest after a cycle"), PrismSkeleton::PulseAmount(2.0, 2.f), 0.f, 0.001f);

	// Shimmer: the light enters fully off the left edge and leaves fully off the right one.
	TestEqual(TEXT("The light starts left of the window"), PrismSkeleton::ShimmerCenter(0.0, 1.f, 1000.f, 200.f), -100.f, 0.01f);
	TestEqual(TEXT("Half way it is past the middle by the band's travel"), PrismSkeleton::ShimmerCenter(0.5, 1.f, 1000.f, 200.f), 500.f, 0.01f);
	TestEqual(TEXT("Same moment, same light, whatever the block"), PrismSkeleton::ShimmerCenter(10.5, 1.f, 1000.f, 200.f), 500.f, 0.01f);

	FStops Stops;
	// A block from 100 to 300, a light 100 wide.
	TestFalse(TEXT("A light left of the block draws nothing"), PrismSkeleton::ComputeShimmerStops(100.f, 200.f, 20.f, 100.f, Stops));
	TestFalse(TEXT("A light right of the block draws nothing"), PrismSkeleton::ComputeShimmerStops(100.f, 200.f, 360.f, 100.f, Stops));
	TestTrue(TEXT("A light inside the block: clear, full, clear"),
		PrismSkeleton::ComputeShimmerStops(100.f, 200.f, 200.f, 100.f, Stops) && Stops.Num() == 3
		&& StopIs(Stops[0], 0.25f, 0.f) && StopIs(Stops[1], 0.5f, 1.f) && StopIs(Stops[2], 0.75f, 0.f));
	TestTrue(TEXT("A light half over the left edge is cut there, part strength"),
		PrismSkeleton::ComputeShimmerStops(100.f, 200.f, 75.f, 100.f, Stops) && Stops.Num() == 2
		&& StopIs(Stops[0], 0.f, 0.5f) && StopIs(Stops[1], 0.125f, 0.f));
	TestTrue(TEXT("A light wider than the block is cut on both sides"),
		PrismSkeleton::ComputeShimmerStops(100.f, 200.f, 200.f, 800.f, Stops) && Stops.Num() == 3
		&& StopIs(Stops[0], 0.f, 0.75f) && StopIs(Stops[1], 0.5f, 1.f) && StopIs(Stops[2], 1.f, 0.75f));

	// Size: Min Size fills in only what the content lacks.
	const FVector2D Min(120.0, 14.0);
	TestTrue(TEXT("No content: Min Size"), PrismSkeleton::ComputeDesiredSize(FVector2D::ZeroVector, Min, false).Equals(Min));
	TestTrue(TEXT("A 48 x 48 picture stays square"), PrismSkeleton::ComputeDesiredSize(FVector2D(48.0, 48.0), Min, true).Equals(FVector2D(48.0, 48.0)));
	TestTrue(TEXT("An empty text gets Min Size's width and keeps its line height"), PrismSkeleton::ComputeDesiredSize(FVector2D(0.0, 19.0), Min, true).Equals(FVector2D(120.0, 19.0)));

	// A Circle is the largest square that fits; a Rounded block takes all the room.
	TestTrue(TEXT("Circle in a wide room is round"), PrismSkeleton::ComputeBlockSize(FVector2f(120.f, 48.f), EPrismSkeletonShape::Circle).Equals(FVector2f(48.f, 48.f)));
	TestTrue(TEXT("Circle in a tall room is round"), PrismSkeleton::ComputeBlockSize(FVector2f(30.f, 80.f), EPrismSkeletonShape::Circle).Equals(FVector2f(30.f, 30.f)));
	TestTrue(TEXT("Rounded takes the whole room"), PrismSkeleton::ComputeBlockSize(FVector2f(120.f, 48.f), EPrismSkeletonShape::Rounded).Equals(FVector2f(120.f, 48.f)));

	// Corners: a Circle rounds all four alike (a quarter disc when only one had the radius); Rounded keeps the look's.
	const FVector4f Circle = PrismSkeleton::ComputeBlockRadii(EPrismSkeletonShape::Circle, FVector4f(1.f, 2.f, 3.f, 4.f));
	TestTrue(TEXT("Circle: all four corners share one large radius"), Circle.X > 1000.f && Circle.X == Circle.Y && Circle.X == Circle.Z && Circle.X == Circle.W);
	TestTrue(TEXT("Rounded: the look's four radii"), PrismSkeleton::ComputeBlockRadii(EPrismSkeletonShape::Rounded, FVector4f(1.f, 2.f, 3.f, 4.f)) == FVector4f(1.f, 2.f, 3.f, 4.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSkeletonWidgetTest, "PrismUI.Widgets.Skeleton", PrismTests::Flags)
bool FPrismSkeletonWidgetTest::RunTest(const FString& Parameters)
{
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismSkeleton* Skeleton = NewObject<UPrismSkeleton>(GetTransientPackage());
	UPrismSpinner* Content = NewObject<UPrismSpinner>(GetTransientPackage());
	Skeleton->AddChild(Content);
	{
		const TSharedRef<SWidget> Slate = Skeleton->TakeWidget();
		const TSharedPtr<SPrismSkeleton> Block = Skeleton->GetSlateSkeleton();
		if (!TestTrue(TEXT("The widget has a Slate skeleton"), Block.IsValid()))
		{
			return false;
		}
		const TSharedRef<SWidget> ContentSlate = Content->TakeWidget();
		const TSharedPtr<SWidget> Holder = ContentSlate->GetParentWidget();
		TestEqual(TEXT("Skeleton and content register for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 2);
		TestTrue(TEXT("Inactive: the content shows and nothing animates"), !Block->IsActive() && !Block->IsAnimating() && Holder.IsValid() && Holder->GetVisibility().IsVisible());

		// The content is a 24 px spinner; Min Size (default 120 x 14) does not stretch content that has a size.
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Content with a size keeps it"), Slate->GetDesiredSize().Equals(FVector2D(24.0, 24.0), 0.01f));

		Skeleton->SetActive(true);
		TestTrue(TEXT("Active: the block animates"), Block->IsActive() && Block->IsAnimating());
		TestTrue(TEXT("Active: the content is hidden but keeps its layout"), Holder->GetVisibility() == EVisibility::Hidden);
		TestTrue(TEXT("The content's own visibility is untouched"), Content->GetVisibility() == ESlateVisibility::HitTestInvisible);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("Active, the size does not change"), Slate->GetDesiredSize().Equals(FVector2D(24.0, 24.0), 0.01f));

		// A still look needs no timer.
		FPrismSkeletonLook Still;
		Still.Motion = EPrismSkeletonMotion::None;
		Skeleton->SetLook(Still);
		TestFalse(TEXT("No motion, no timer"), Block->IsAnimating());

		Skeleton->SetActive(false);
		TestTrue(TEXT("Inactive again: the content shows"), Holder->GetVisibility().IsVisible());

		Skeleton->SetMinSize(FVector2D(10.0, 40.0));
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A larger Min Size does not stretch content that has a size"), Slate->GetDesiredSize().Equals(FVector2D(24.0, 24.0), 0.01f));
	}
	Skeleton->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters both"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);

	// Without content: a block of Min Size.
	UPrismSkeleton* Bare = NewObject<UPrismSkeleton>(GetTransientPackage());
	const TSharedRef<SWidget> BareSlate = Bare->TakeWidget();
	BareSlate->SlatePrepass(1.f);
	TestTrue(TEXT("A skeleton without content is its Min Size"), BareSlate->GetDesiredSize().Equals(FVector2D(120.0, 14.0), 0.01f));
	Bare->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSkeletonsActiveTest, "PrismUI.Widgets.SetSkeletonsActive", PrismTests::Flags)
bool FPrismSkeletonsActiveTest::RunTest(const FString& Parameters)
{
	UWorld* World = PrismSkeletonTestsPrivate::FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the user widgets in"), World))
	{
		return false;
	}

	// A screen with two skeletons of its own and a nested user widget holding a third.
	UPrismTestListHost* Screen = CreateWidget<UPrismTestListHost>(World, UPrismTestListHost::StaticClass());
	UVerticalBox* Box = Screen->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Box"));
	Screen->WidgetTree->RootWidget = Box;
	UPrismSkeleton* Name = Screen->WidgetTree->ConstructWidget<UPrismSkeleton>(UPrismSkeleton::StaticClass(), TEXT("Name"));
	UPrismSkeleton* Avatar = Screen->WidgetTree->ConstructWidget<UPrismSkeleton>(UPrismSkeleton::StaticClass(), TEXT("Avatar"));
	Box->AddChild(Name);
	Box->AddChild(Avatar);

	UPrismTestListHost* Row = CreateWidget<UPrismTestListHost>(World, UPrismTestListHost::StaticClass());
	UPrismSkeleton* Level = Row->WidgetTree->ConstructWidget<UPrismSkeleton>(UPrismSkeleton::StaticClass(), TEXT("Level"));
	Row->WidgetTree->RootWidget = Level;
	Box->AddChild(Row);

	UPrismSkeleton::SetSkeletonsActive(Screen, true);
	TestTrue(TEXT("From the screen: its own skeletons and the nested one turn on"), Name->IsActive() && Avatar->IsActive() && Level->IsActive());

	UPrismSkeleton::SetSkeletonsActive(Box, false);
	TestTrue(TEXT("From a panel: everything under it turns off, nested user widgets included"), !Name->IsActive() && !Avatar->IsActive() && !Level->IsActive());

	UPrismSkeleton::SetSkeletonsActive(Avatar, true);
	TestTrue(TEXT("A skeleton given as the root counts itself"), Avatar->IsActive() && !Name->IsActive());

	UPrismSkeleton::SetSkeletonsActive(nullptr, true);
	TestFalse(TEXT("No root does nothing"), Name->IsActive());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSkeletonLightCutTest, "PrismUI.Loading.SkeletonLightCut", PrismTests::Flags)
bool FPrismSkeletonLightCutTest::RunTest(const FString& Parameters)
{
	// A 100 x 10 block as two triangles, fully covered; a light from 20 to 80, full at 50.
	TArray<FPrismMeshVertex> Vertices;
	for (const FVector2f& Position : { FVector2f(0.f, 0.f), FVector2f(100.f, 0.f), FVector2f(100.f, 10.f), FVector2f(0.f, 10.f) })
	{
		Vertices.Add({ Position, FVector2f::ZeroVector, FLinearColor::White });
	}
	const TArray<SlateIndex> Indices = { 0, 1, 2, 0, 2, 3 };
	TArray<FPrismPaintStop, TInlineAllocator<4>> Stops;
	TestTrue(TEXT("The light is over the block"), PrismSkeleton::ComputeShimmerStops(0.f, 100.f, 50.f, 60.f, Stops));

	PrismPath::FStrokeMesh Light;
	PrismSkeleton::CutToBand(Vertices, Indices, 100.f, Stops, Light);
	bool bInBand = true;
	float PeakAlpha = 0.f;
	for (int32 Index = 0; Index < Light.NumVertices(); ++Index)
	{
		bInBand &= Light.Positions[Index].X >= 20.f - 0.001f && Light.Positions[Index].X <= 80.f + 0.001f;
		PeakAlpha = FMath::Max(PeakAlpha, Light.Alphas[Index]);
		if (FMath::IsNearlyEqual(Light.Positions[Index].X, 20.f, 0.001f) || FMath::IsNearlyEqual(Light.Positions[Index].X, 80.f, 0.001f))
		{
			bInBand &= FMath::IsNearlyZero(Light.Alphas[Index], 0.001f);
		}
	}
	TestTrue(TEXT("The light stays within its band and is clear at its ends"), bInBand);
	TestEqual(TEXT("Full at its centre"), PeakAlpha, 1.f, 0.001f);
	float Area = 0.f;
	for (int32 Index = 0; Index + 2 < Light.Indices.Num(); Index += 3)
	{
		const FVector2f A = Light.Positions[Light.Indices[Index]];
		const FVector2f B = Light.Positions[Light.Indices[Index + 1]];
		const FVector2f C = Light.Positions[Light.Indices[Index + 2]];
		Area += FMath::Abs((B - A) ^ (C - A)) * 0.5f;
	}
	TestEqual(TEXT("The pieces cover the band across the block once (60 x 10)"), Area, 600.f, 0.1f);

	// Half covered at the block's edge: the light keeps the block's soft edge.
	Vertices[2].Color.A = 0.f;
	Vertices[3].Color.A = 0.f;
	Light.Reset();
	PrismSkeleton::CutToBand(Vertices, Indices, 100.f, Stops, Light);
	bool bEdgeSoft = true;
	for (int32 Index = 0; Index < Light.NumVertices(); ++Index)
	{
		if (FMath::IsNearlyEqual(Light.Positions[Index].Y, 10.f, 0.001f))
		{
			bEdgeSoft &= FMath::IsNearlyZero(Light.Alphas[Index], 0.001f);
		}
	}
	TestTrue(TEXT("Where the block fades out, so does the light"), bEdgeSoft);

	TestFalse(TEXT("A light off the block makes no stops"), PrismSkeleton::ComputeShimmerStops(0.f, 100.f, 500.f, 60.f, Stops));
	return true;
}

#endif
