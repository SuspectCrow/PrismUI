// The Fade effect of a scroll style: content fades out to whatever is behind the scroll box.

#include "Slate/SPrismScrollBar.h"
#include "Slate/SPrismScrollFrame.h"
#include "Tests/PrismTextDrawTestCommon.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismScrollFadeTestsPrivate
{
	using namespace PrismTextDrawTests;

	/** A 40 x 100 view of white content that has more above and below it, with a fade 20 deep at both ends. */
	struct FView
	{
		TSharedRef<SPrismScrollBar> Bar = SNew(SPrismScrollBar);
		TSharedPtr<SPrismScrollFrame> Frame;

		explicit FView(bool bFade)
		{
			Bar->SetState(0.4f, 0.2f);
			SAssignNew(Frame, SPrismScrollFrame)
				.ScrollBar(Bar)
				.Content(SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox")));
			Frame->SetPlacement(EPrismScrollBarPlacement::Overlay, 0.f, Orient_Vertical);
			Frame->GetEdges()->SetEdges(true, FPrismShapeDesc(), FPrismShapeDesc(), 20.f, Orient_Vertical);
			Frame->GetEdges()->SetFade(bFade);
			Bar->SetVisibility(EVisibility::Collapsed);
		}
	};

	TSharedRef<SWidget> MakeGround(const FLinearColor& Left, const FLinearColor& Right)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox")).ColorAndOpacity(Left)]
			+ SHorizontalBox::Slot().FillWidth(1.f)[SNew(SImage).Image(FCoreStyle::Get().GetBrush("GenericWhiteBox")).ColorAndOpacity(Right)];
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollFadeDrawTest, "PrismUI.Scroll.FadeDraw", PrismTextDrawTests::DrawFlags)
bool FPrismScrollFadeDrawTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollFadeTestsPrivate;

	FIntPoint Size;
	TArray<FLinearColor> Pixels;
	const auto At = [&Pixels, &Size](int32 X, int32 Y) { return Pixels[Y * Size.X + X]; };

	// White content over a ground that is red on its left and blue on its right.
	const FView Fading(true);
	const TSharedRef<SWidget> OnPicture = SNew(SBox).WidthOverride(40.f).HeightOverride(100.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()[MakeGround(FLinearColor::Red, FLinearColor::Blue)]
		+ SOverlay::Slot()[Fading.Frame.ToSharedRef()]
	];
	for (const FVector2f& WindowPosition : { FVector2f::ZeroVector, FVector2f(300.f, 200.f) })
	{
		const FString Where = WindowPosition.IsZero() ? TEXT("") : TEXT(" (as a Retainer Box draws it)");
		if (!TestTrue(TEXT("The view draws") + Where, Draw(OnPicture, 1.f, Size, Pixels, WindowPosition)))
		{
			return false;
		}
		TestTrue(TEXT("At the top edge the ground shows, red on the left") + Where + At(10, 0).ToString(), At(10, 0).R > 0.95f && At(10, 0).G < 0.05f);
		TestTrue(TEXT("...and blue on the right") + Where + At(30, 0).ToString(), At(30, 0).B > 0.95f && At(30, 0).G < 0.05f);
		TestTrue(TEXT("Half way in it is half the content") + Where + At(10, 10).ToString(), FMath::IsNearlyEqual(At(10, 10).G, 0.525f, 0.06f) && At(10, 10).R > 0.95f);
		TestTrue(TEXT("Past the strip it is all content") + Where + At(10, 50).ToString(), At(10, 50).G > 0.99f && At(10, 21).G > 0.99f);
		TestTrue(TEXT("The bottom edge does the same the other way") + Where + At(30, 99).ToString(), At(30, 99).G < 0.05f && At(30, 79).G > 0.99f);
		TestTrue(TEXT("The picture stays opaque") + Where, At(10, 0).A > 0.99f && At(10, 10).A > 0.99f);
	}

	// Over nothing the content fades to nothing, as in a Retainer Box's own target.
	const FView Alone(true);
	if (TestTrue(TEXT("The view alone draws"), Draw(SNew(SBox).WidthOverride(40.f).HeightOverride(100.f)[Alone.Frame.ToSharedRef()], 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("Its opacity fades too: ") + At(10, 0).ToString() + At(10, 10).ToString(), At(10, 0).A < 0.05f && FMath::IsNearlyEqual(At(10, 10).A, 0.525f, 0.06f) && At(10, 50).A > 0.99f);
	}

	// Scrolled to the very start only the far edge fades.
	Alone.Bar->SetState(0.f, 0.2f);
	if (TestTrue(TEXT("The view at its start draws"), Draw(SNew(SBox).WidthOverride(40.f).HeightOverride(100.f)[Alone.Frame.ToSharedRef()], 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("At the start the top does not fade"), At(10, 0).A > 0.99f && At(10, 99).A < 0.05f);
	}

	// Cut off by a box around it, it leaves the neighbour below alone, though its bottom strip would reach over it.
	const FView Cut(true);
	const TSharedRef<SWidget> Neighbours = SNew(SBox).WidthOverride(40.f).HeightOverride(100.f)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).HeightOverride(60.f).Clipping(EWidgetClipping::ClipToBounds)
			[
				SNew(SBox).HeightOverride(60.f).VAlign(VAlign_Top)
				[
					SNew(SBox).HeightOverride(100.f)[Cut.Frame.ToSharedRef()]
				]
			]
		]
		+ SVerticalBox::Slot().FillHeight(1.f)[MakeGround(FLinearColor::Red, FLinearColor::Red)]
	];
	if (TestTrue(TEXT("The cut view draws"), Draw(Neighbours, 1.f, Size, Pixels)))
	{
		TestTrue(TEXT("The neighbour is whole: ") + At(10, 99).ToString() + At(10, 85).ToString(), At(10, 99).R > 0.99f && At(10, 99).A > 0.99f && At(10, 85).A > 0.99f);
	}
	return true;
}

#endif
