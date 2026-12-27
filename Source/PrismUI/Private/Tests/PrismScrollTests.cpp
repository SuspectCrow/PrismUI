#include "Components/Spacer.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Slate/SPrismScrollBar.h"
#include "Slate/SPrismScrollFrame.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/Layout/SScrollBarTrack.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/PrismScrollBarLook.h"
#include "Widgets/PrismScrollBox.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismScrollTestsPrivate
{
	bool SameRect(const FSlateRect& A, const FSlateRect& B)
	{
		return FMath::IsNearlyEqual(A.Left, B.Left, 0.01f) && FMath::IsNearlyEqual(A.Top, B.Top, 0.01f)
			&& FMath::IsNearlyEqual(A.Right, B.Right, 0.01f) && FMath::IsNearlyEqual(A.Bottom, B.Bottom, 0.01f);
	}

	/** A Prism Scroll Box whose content is one spacer of the given size. */
	UPrismScrollBox* MakeScrollBox(FVector2D ContentSize)
	{
		UPrismScrollBox* Widget = NewObject<UPrismScrollBox>(GetTransientPackage());
		USpacer* Spacer = NewObject<USpacer>(Widget);
		Spacer->SetSize(ContentSize);
		Widget->AddChild(Spacer);
		return Widget;
	}

	/** Lets the engine's scroll box measure itself in a view of the given size and hand its state to the bar. */
	void TickScrollBox(SScrollBox& ScrollBox, FVector2f ViewSize)
	{
		ScrollBox.SlatePrepass(1.f);
		ScrollBox.Tick(FGeometry::MakeRoot(ViewSize, FSlateLayoutTransform()), 0.0, 0.016f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBarGeometryTest, "PrismUI.Scroll.BarGeometry", PrismTests::Flags)
bool FPrismScrollBarGeometryTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollTestsPrivate;

	// Padding 2 on every side, 6 thick at rest and 10 under the pointer: the bar is 10 + 2 + 2 = 14 across.
	FPrismScrollBarLayout Layout;
	Layout.Thickness = 6.f;
	Layout.HoverThickness = 10.f;
	Layout.Padding = FMargin(2.f);
	TestEqual(TEXT("The bar takes the larger thickness and the padding"), Layout.GetCrossSize(Orient_Vertical), 14.f, 0.001f);

	const float MinThumb = 35.f;
	const FVector2f BarSize(14.f, 200.f);
	FSlateRect Track;
	FSlateRect Thumb;
	SPrismScrollBar::ComputeRects(Layout, Orient_Vertical, BarSize, 6.f, MinThumb, 0.5f, 0.25f, Track, Thumb);

	// The track runs inside the padding and keeps to the outer edge: x from 14 - 2 - 6 = 6 to 12.
	TestTrue(TEXT("The track is held against the outer edge"), SameRect(Track, FSlateRect(6.f, 2.f, 12.f, 198.f)));

	// The thumb's span along the bar is the engine's own, so it is drawn where the engine hit-tests it.
	const FGeometry TrackGeometry = FGeometry::MakeRoot(FVector2f(6.f, 196.f), FSlateLayoutTransform());
	const SScrollBarTrack::FTrackSizeInfo Engine(TrackGeometry, Orient_Vertical, MinThumb, 0.25f, 0.5f);
	TestEqual(TEXT("The thumb starts where the engine's does"), Thumb.Top, 2.f + Engine.ThumbStart, 0.01f);
	TestEqual(TEXT("...and is as long"), Thumb.Bottom - Thumb.Top, Engine.ThumbSize, 0.01f);
	TestTrue(TEXT("...and as thick as the track"), FMath::IsNearlyEqual(Thumb.Left, 6.f) && FMath::IsNearlyEqual(Thumb.Right, 12.f));

	SPrismScrollBar::ComputeRects(Layout, Orient_Vertical, BarSize, 10.f, MinThumb, 0.f, 0.25f, Track, Thumb);
	TestTrue(TEXT("Thicker, it grows towards the content, not past the outer edge"), FMath::IsNearlyEqual(Track.Left, 2.f) && FMath::IsNearlyEqual(Track.Right, 12.f));
	TestEqual(TEXT("At the top, the thumb starts at the track's start"), Thumb.Top, 2.f, 0.01f);

	SPrismScrollBar::ComputeRects(Layout, Orient_Vertical, BarSize, 40.f, MinThumb, 0.f, 0.25f, Track, Thumb);
	TestEqual(TEXT("A thickness wider than the bar is cut to the space inside the padding"), Track.Right - Track.Left, 10.f, 0.01f);

	SPrismScrollBar::ComputeRects(Layout, Orient_Vertical, BarSize, 6.f, MinThumb, 0.f, 1.f, Track, Thumb);
	TestTrue(TEXT("With nothing to scroll there is no thumb"), Thumb.GetArea() <= 0.f);
	TestTrue(TEXT("...but the track is still there"), Track.GetArea() > 0.f);

	// Horizontal: the same along x, the thickness held against the bottom.
	SPrismScrollBar::ComputeRects(Layout, Orient_Horizontal, FVector2f(200.f, 14.f), 6.f, MinThumb, 0.f, 0.5f, Track, Thumb);
	TestTrue(TEXT("Horizontal: the track runs along x against the bottom"), SameRect(Track, FSlateRect(2.f, 6.f, 198.f, 12.f)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBarBehaviourTest, "PrismUI.Scroll.BarBehaviour", PrismTests::Flags)
bool FPrismScrollBarBehaviourTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SPrismScrollBar> Bar = SNew(SPrismScrollBar);
	FPrismScrollBarLayout Layout;
	Layout.Thickness = 6.f;
	Layout.HoverThickness = 10.f;
	Layout.AutoHideDelay = 1.f;
	Layout.Transition.Duration = 0.2f;

	// When Needed: with nothing to scroll the engine collapses the bar, so it takes no room beside the content.
	Layout.Visibility = EPrismScrollBarVisibility::WhenNeeded;
	Bar->SetLayout(Layout);
	Bar->SetState(0.f, 1.f);
	TestFalse(TEXT("When Needed: nothing to scroll, not needed"), Bar->IsNeeded());
	TestTrue(TEXT("...and collapsed"), Bar->ShouldBeVisible() == EVisibility::Collapsed);
	Bar->SetState(0.f, 0.5f);
	TestTrue(TEXT("...something to scroll: visible"), Bar->ShouldBeVisible() == EVisibility::Visible);

	Layout.Visibility = EPrismScrollBarVisibility::Always;
	Bar->SetLayout(Layout);
	Bar->SetState(0.f, 1.f);
	TestTrue(TEXT("Always: visible with nothing to scroll"), Bar->ShouldBeVisible() == EVisibility::Visible);
	TestEqual(TEXT("...at full opacity"), Bar->GetCurrentOpacity(), 1.f, 0.001f);

	// Auto Hide: shown at first, faded out once the wait is over.
	Layout.Visibility = EPrismScrollBarVisibility::AutoHide;
	Bar->SetLayout(Layout);
	Bar->SetState(0.f, 0.5f);
	TestEqual(TEXT("Auto Hide: shown at first"), Bar->GetCurrentOpacity(), 1.f, 0.001f);
	TestTrue(TEXT("...and waiting to fade"), Bar->IsAnimating());
	Bar->Advance(0.5f);
	TestEqual(TEXT("...still shown before the wait is over"), Bar->GetCurrentOpacity(), 1.f, 0.001f);
	Bar->Advance(0.6f);
	Bar->Advance(1.f);
	TestEqual(TEXT("...faded out after it"), Bar->GetCurrentOpacity(), 0.f, 0.001f);
	TestFalse(TEXT("...and nothing runs any more"), Bar->IsAnimating());

	// A new layout of the same content (only the visible share changes) is not a scroll and keeps it hidden.
	Bar->SetState(0.f, 0.4f);
	Bar->Advance(0.3f);
	TestEqual(TEXT("A new visible share does not wake it"), Bar->GetCurrentOpacity(), 0.f, 0.001f);
	Bar->SetState(0.3f, 0.4f);
	Bar->Advance(0.3f);
	TestEqual(TEXT("A scroll fades it back in"), Bar->GetCurrentOpacity(), 1.f, 0.001f);

	// Under the pointer it grows and stays; once the pointer leaves it shrinks and the wait starts over.
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(14.f, 200.f), FSlateLayoutTransform());
	const FPointerEvent Pointer(0, FVector2D(7.0, 100.0), FVector2D(7.0, 100.0), TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
	Bar->OnMouseEnter(Geometry, Pointer);
	TestTrue(TEXT("The pointer over the bar is interacting"), Bar->IsInteracting());
	Bar->Advance(0.3f);
	TestEqual(TEXT("Under the pointer it is Hover Thickness"), Bar->GetCurrentThickness(), 10.f, 0.001f);
	Bar->Advance(5.f);
	TestEqual(TEXT("...and does not fade however long the pointer stays"), Bar->GetCurrentOpacity(), 1.f, 0.001f);
	Bar->OnMouseLeave(Pointer);
	Bar->Advance(0.3f);
	TestEqual(TEXT("The pointer gone, it is Thickness again"), Bar->GetCurrentThickness(), 6.f, 0.001f);
	TestEqual(TEXT("...still shown during the wait"), Bar->GetCurrentOpacity(), 1.f, 0.001f);
	Bar->Advance(1.f);
	Bar->Advance(0.3f);
	TestEqual(TEXT("...and faded after it"), Bar->GetCurrentOpacity(), 0.f, 0.001f);

	// Growing never changes the room the bar takes.
	TestEqual(TEXT("The room across is the same at rest and under the pointer"), Bar->GetLayout().GetCrossSize(Orient_Vertical), 14.f, 0.001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollEdgeShadowsTest, "PrismUI.Scroll.EdgeShadows", PrismTests::Flags)
bool FPrismScrollEdgeShadowsTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollTestsPrivate;

	// 400 of content in a 100 view (a quarter), strips 24 deep.
	float Start = -1.f;
	float End = -1.f;
	SPrismScrollEdges::ComputeOpacities(0.f, 0.75f, 0.25f, 100.f, 24.f, Start, End);
	TestTrue(TEXT("At the top: no top strip, a full bottom one"), FMath::IsNearlyZero(Start) && FMath::IsNearlyEqual(End, 1.f));
	SPrismScrollEdges::ComputeOpacities(6.f / 400.f, 0.75f - 6.f / 400.f, 0.25f, 100.f, 24.f, Start, End);
	TestEqual(TEXT("6 units down, the top strip is a quarter in"), Start, 0.25f, 0.001f);
	SPrismScrollEdges::ComputeOpacities(0.75f - 12.f / 400.f, 12.f / 400.f, 0.25f, 100.f, 24.f, Start, End);
	TestTrue(TEXT("12 units from the end: a full top strip, a half bottom one"), FMath::IsNearlyEqual(Start, 1.f) && FMath::IsNearlyEqual(End, 0.5f, 0.001f));
	SPrismScrollEdges::ComputeOpacities(-0.02f, 0.f, 0.25f, 100.f, 24.f, Start, End);
	TestTrue(TEXT("Pulled past the start, nothing below zero"), FMath::IsNearlyZero(Start) && FMath::IsNearlyZero(End));
	SPrismScrollEdges::ComputeOpacities(0.f, 0.f, 1.f, 100.f, 24.f, Start, End);
	TestTrue(TEXT("Nothing to scroll, no strips"), FMath::IsNearlyZero(Start) && FMath::IsNearlyZero(End));

	// The strip is designed for the top edge; the other edges turn its gradient and corners clockwise.
	FPrismShapeAppearance Top;
	Top.Fills.Add(FPrismFill::MakeLinearGradient(180.f, FPrismColor(FLinearColor::Black), FPrismColor(FLinearColor::Transparent)));
	FPrismFill Radial;
	Radial.Type = EPrismFillType::RadialGradient;
	Radial.Center = FVector2D(0.5, 0.0);
	Radial.Radius = FVector2D(1.0, 0.25);
	Top.Fills.Add(Radial);
	Top.CornerRadius.Radii = FVector4(1.0, 2.0, 3.0, 4.0);

	const FPrismShapeAppearance Bottom = PrismScrollBarLook::FaceEdge(Top, 180);
	TestEqual(TEXT("Bottom: the gradient points up"), Bottom.Fills[0].Angle, 0.f, 0.001f);
	TestTrue(TEXT("Bottom: a centre at the top moves to the bottom"), Bottom.Fills[1].Center.Equals(FVector2D(0.5, 1.0), 0.001));
	TestTrue(TEXT("Bottom: the corners turn half way round"), Bottom.CornerRadius.Radii.Equals(FVector4(3.0, 4.0, 1.0, 2.0)));

	const FPrismShapeAppearance Left = PrismScrollBarLook::FaceEdge(Top, 270);
	TestEqual(TEXT("Left: the gradient points right"), Left.Fills[0].Angle, 90.f, 0.001f);
	TestTrue(TEXT("Left: a centre at the top moves to the left"), Left.Fills[1].Center.Equals(FVector2D(0.0, 0.5), 0.001));
	TestTrue(TEXT("Left: the radii swap axes"), Left.Fills[1].Radius.Equals(FVector2D(0.25, 1.0), 0.001));

	const FPrismShapeAppearance Right = PrismScrollBarLook::FaceEdge(Top, 90);
	TestEqual(TEXT("Right: the gradient points left"), Right.Fills[0].Angle, 270.f, 0.001f);
	TestTrue(TEXT("Right: the corners turn a quarter clockwise"), Right.CornerRadius.Radii.Equals(FVector4(4.0, 1.0, 2.0, 3.0)));

	// The widget hands both strips to Slate, and the switch turns them off.
	UPrismScrollBox* Widget = MakeScrollBox(FVector2D(100.0, 400.0));
	{
		Widget->TakeWidget();
		const TSharedPtr<SPrismScrollEdges> Edges = Widget->GetScrollFrame()->GetEdges();
		TestTrue(TEXT("Edge strips are on by default"), Edges->AreEdgesShown());
		TestEqual(TEXT("...24 deep"), Edges->GetEdgeSize(), 24.f, 0.001f);
		TestTrue(TEXT("...with the style's gradient on both"), Edges->GetStartShape().Fills.Num() == 1 && Edges->GetEndShape().Fills.Num() == 1);
		Widget->SetShowEdgeShadows(false);
		TestFalse(TEXT("Edge Shadows off draws none"), Edges->AreEdgesShown());
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxPlacementTest, "PrismUI.Widgets.ScrollBoxPlacement", PrismTests::Flags)
bool FPrismScrollBoxPlacementTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollTestsPrivate;

	UPrismScrollBox* Widget = MakeScrollBox(FVector2D(100.0, 400.0));
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismScrollBar> Bar = Widget->GetPrismScrollBar();
		const TSharedPtr<SScrollBox> ScrollBox = StaticCastSharedPtr<SScrollBox>(Widget->GetScrollFrame()->GetContent());

		Slate->SlatePrepass(1.f);
		const double WithoutBar = Slate->GetDesiredSize().X;

		// Something to scroll: Beside makes room for the bar and the gap (4) next to the content.
		TickScrollBox(*ScrollBox, FVector2f(100.f, 100.f));
		Slate->SlatePrepass(1.f);
		const float Cross = Bar->GetLayout().GetCrossSize(Orient_Vertical);
		TestEqual(TEXT("Beside: the bar and the gap are added to the content's width"), static_cast<float>(Slate->GetDesiredSize().X), static_cast<float>(WithoutBar) + 4.f + Cross, 0.01f);

		Widget->SetBarPlacement(EPrismScrollBarPlacement::Overlay);
		Slate->SlatePrepass(1.f);
		TestEqual(TEXT("Overlay: the content keeps its width"), static_cast<float>(Slate->GetDesiredSize().X), static_cast<float>(WithoutBar), 0.01f);

		// The thumb follows the pointer over the bar.
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);
		const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(Cross, 100.f), FSlateLayoutTransform());
		const FPointerEvent Pointer(0, FVector2D(7.0, 50.0), FVector2D(7.0, 50.0), TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
		Bar->OnMouseEnter(Geometry, Pointer);
		TestTrue(TEXT("Hovered is a thumb state while the pointer is over the bar"), EnumHasAnyFlags(Widget->GetThumbStateFlags(), EPrismWidgetState::Hovered));
		Bar->Advance(1.f);
		TestTrue(TEXT("...and the thumb turns Text.Disabled"), PrismTests::NearlyEqual(Bar->GetThumbState().Shape.Fills[0].Color, Theme->GetColor(TEXT("Text.Disabled"))));
		Bar->OnMouseLeave(Pointer);
		Bar->Advance(1.f);
		TestTrue(TEXT("The pointer gone, it is Border.Strong again"), PrismTests::NearlyEqual(Bar->GetThumbState().Shape.Fills[0].Color, Theme->GetColor(TEXT("Border.Strong"))));
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxWidgetTest, "PrismUI.Widgets.ScrollBox", PrismTests::Flags)
bool FPrismScrollBoxWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollTestsPrivate;
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismScrollBox* Widget = MakeScrollBox(FVector2D(10.0, 400.0));
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismScrollFrame> Frame = Widget->GetScrollFrame();
		const TSharedPtr<SPrismScrollBar> Bar = Widget->GetPrismScrollBar();
		if (!TestTrue(TEXT("The widget is a frame with a Prism bar"), Frame.IsValid() && Bar.IsValid() && &Slate.Get() == Frame.Get()))
		{
			return false;
		}
		const TSharedPtr<SScrollBox> ScrollBox = StaticCastSharedPtr<SScrollBox>(Frame->GetContent());
		TestTrue(TEXT("The frame holds the engine's scroll box"), ScrollBox.IsValid());
		TestEqual(TEXT("The scroll box registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);
		TestTrue(TEXT("Wheel scrolling is animated by default"), Widget->IsAnimateWheelScrolling());

		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);
		const FPrismShapeDesc& ThumbShape = Bar->GetThumbState().Shape;
		TestTrue(TEXT("The thumb is the theme's Border.Strong"), ThumbShape.Fills.Num() == 1 && PrismTests::NearlyEqual(ThumbShape.Fills[0].Color, Theme->GetColor(TEXT("Border.Strong"))));

		// 400 of content in a 100 tall view: a quarter is visible, and the scroll box tells the Prism bar so.
		TickScrollBox(*ScrollBox, FVector2f(100.f, 100.f));
		// (The engine measures its panel a pixel short of the view, so the share is close to, not exactly, a quarter.)
		TestEqual(TEXT("The bar shows the scroll box's visible share"), Bar->ThumbSizeFraction(), ScrollBox->GetViewFraction(), 0.0001f);
		TestEqual(TEXT("...about a quarter"), Bar->ThumbSizeFraction(), 0.25f, 0.01f);
		TestTrue(TEXT("...and is needed"), Bar->IsNeeded());

		Widget->SetScrollOffset(150.f);
		TickScrollBox(*ScrollBox, FVector2f(100.f, 100.f));
		TestEqual(TEXT("Scrolling moves the bar's thumb"), Bar->DistanceFromTop(), ScrollBox->GetViewOffsetFraction(), 0.0001f);
		TestEqual(TEXT("...to where the offset is"), Bar->DistanceFromTop(), 150.f / 400.f, 0.01f);

		// The engine's own bar settings, pushed by the engine on every sync, do not survive Prism's.
		Widget->SetScrollbarThickness(FVector2D(30.0, 30.0));
		Widget->SynchronizeProperties();
		TestEqual(TEXT("The bar keeps Prism's thickness after a sync"), Bar->GetLayout().GetCrossSize(Orient_Vertical), 14.f, 0.001f);

		UPrismScrollStyle* Style = NewObject<UPrismScrollStyle>(GetTransientPackage());
		Style->Look.Thickness = FPrismScalar(12.f);
		Style->Look.HoverThickness = FPrismScalar(0.f);
		Widget->SetStyle(Style);
		TestEqual(TEXT("A style asset takes over"), Bar->GetLayout().Thickness, 12.f, 0.001f);
		TestEqual(TEXT("...and Hover Thickness 0 keeps the thickness"), Bar->GetLayout().HoverThickness, 12.f, 0.001f);
	}
	Widget->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the scroll box"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismScrollBoxRightStickTest, "PrismUI.Widgets.ScrollBoxRightStick", PrismTests::Flags)
bool FPrismScrollBoxRightStickTest::RunTest(const FString& Parameters)
{
	using namespace PrismScrollTestsPrivate;

	TestEqual(TEXT("Inside the dead zone the stick is at rest"), SPrismScrollFrame::ApplyDeadZone(0.15f), 0.f, 0.0001f);
	TestEqual(TEXT("Past it, the rest is stretched back to 0..1"), SPrismScrollFrame::ApplyDeadZone(0.6f), 0.5f, 0.0001f);
	TestEqual(TEXT("...on both sides"), SPrismScrollFrame::ApplyDeadZone(-1.f), -1.f, 0.0001f);

	UPrismScrollBox* Widget = MakeScrollBox(FVector2D(100.0, 400.0));
	{
		Widget->TakeWidget();
		const TSharedPtr<SPrismScrollFrame> Frame = Widget->GetScrollFrame();
		const TSharedPtr<SScrollBox> ScrollBox = StaticCastSharedPtr<SScrollBox>(Frame->GetContent());
		TickScrollBox(*ScrollBox, FVector2f(100.f, 100.f));
		const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(100.f, 100.f), FSlateLayoutTransform());
		const auto Stick = [](FKey Axis, float Value)
		{
			return FAnalogInputEvent(Axis, FModifierKeysState(), 0, false, 0, 0, Value);
		};

		// Down on the stick (negative) scrolls towards the end, 1200 units a second at full tilt.
		TestTrue(TEXT("The right stick is taken"), Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f)).IsEventHandled());
		Frame->AdvanceStick(0.1f);
		TestEqual(TEXT("A tenth of a second at full tilt scrolls 120"), ScrollBox->GetScrollOffset(), 120.f, 0.01f);
		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, 0.6f));
		Frame->AdvanceStick(0.1f);
		TestEqual(TEXT("Half tilt up scrolls back at half speed"), ScrollBox->GetScrollOffset(), 60.f, 0.01f);
		Frame->AdvanceStick(10.f);
		TestEqual(TEXT("It stops at the start"), ScrollBox->GetScrollOffset(), 0.f, 0.01f);

		TestFalse(TEXT("Back in the dead zone the event is left to others"), Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, 0.1f)).IsEventHandled());
		TestEqual(TEXT("...and the stick is at rest"), Frame->GetStickTilt(), 0.f, 0.0001f);
		TestFalse(TEXT("The other axis is left alone"), Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightX, 1.f)).IsEventHandled());

		if (FBoolProperty* RightStick = FindFProperty<FBoolProperty>(UPrismScrollBox::StaticClass(), TEXT("bRightStickScroll")))
		{
			RightStick->SetPropertyValue_InContainer(Widget, false);
		}
		Widget->SynchronizeProperties();
		TestFalse(TEXT("Right Stick Scroll off: the stick is left alone"), Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f)).IsEventHandled());
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
