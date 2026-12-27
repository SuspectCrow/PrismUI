#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Layout/ArrangedChildren.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismInteractionTestsPrivate
{
	FPrismVisualState MakeState(const FLinearColor& Fill, float Scale = 1.f)
	{
		FPrismVisualState State;
		State.Shape.Fills.Add(FPrismPaint::MakeSolid(Fill));
		State.Scale = Scale;
		return State;
	}

	FPrismResolvedTransition MakeLinear(float Duration, float Delay = 0.f)
	{
		FPrismResolvedTransition Transition;
		Transition.Duration = Duration;
		Transition.Delay = Delay;
		Transition.Curve = FPrismEasingCurve(EPrismEasing::Linear);
		return Transition;
	}

	bool HasFill(const FPrismShapeDesc& Desc, const FLinearColor& Color)
	{
		return Desc.Fills.Num() >= 1 && PrismTests::NearlyEqual(Desc.Fills[0].Color, Color);
	}

	/** Runs a widget's transition to its end, the way a few frames would. */
	void Settle(const UPrismShapeBase* Widget)
	{
		if (Widget)
		{
			if (const TSharedPtr<SPrismShape> Shape = Widget->GetSlateShape())
			{
				Shape->AdvanceTransition(10.f);
			}
		}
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTransitionTest, "PrismUI.Motion.Transition", PrismTests::Flags)
bool FPrismTransitionTest::RunTest(const FString& Parameters)
{
	using namespace PrismInteractionTestsPrivate;

	// Tokens resolve to seconds and a curve.
	FPrismResolvedTransition Resolved;
	FPrismTransition().Resolve(UPrismTheme::GetBuiltInTheme(), Resolved);
	TestEqual(TEXT("Duration.Fast is a tenth of a second"), Resolved.Duration, 0.1f, 0.0001f);
	TestTrue(TEXT("Easing.Standard is ease-out cubic"), Resolved.Curve.Type == EPrismEasing::EaseOutCubic);
	FPrismTransition().Resolve(nullptr, Resolved);
	TestEqual(TEXT("Without a theme the fallback duration is used"), Resolved.Duration, 0.1f, 0.0001f);

	const FPrismResolvedTransition Delayed = MakeLinear(0.2f, 0.1f);
	TestEqual(TEXT("Nothing moves during the delay"), Delayed.Evaluate(0.05f), 0.f, 0.0001f);
	TestEqual(TEXT("Half way after the delay"), Delayed.Evaluate(0.2f), 0.5f, 0.0001f);
	TestTrue(TEXT("Finished after delay plus duration"), Delayed.IsFinished(0.3f) && !Delayed.IsFinished(0.29f));
	TestTrue(TEXT("Zero duration is instant"), MakeLinear(0.f).IsInstant());

	const FPrismVisualState Red = MakeState(FLinearColor::Red, 1.f);
	const FPrismVisualState Blue = MakeState(FLinearColor::Blue, 2.f);

	FPrismVisualTransition Transition;
	FPrismVisualState Out;
	Transition.Start(Red, Blue, MakeLinear(0.2f));
	TestTrue(TEXT("Still running at the half way point"), Transition.Advance(0.1f, Out));
	TestTrue(TEXT("Colour is half way"), HasFill(Out.Shape, FLinearColor(0.5f, 0.f, 0.5f, 1.f)));
	TestEqual(TEXT("Scale is half way"), Out.Scale, 1.5f, 0.001f);

	// Interrupting: a new transition starts from the in-between look, so nothing jumps.
	const FPrismVisualState Mid = Out;
	Transition.Start(Mid, Red, MakeLinear(0.2f));
	Transition.Advance(0.f, Out);
	TestTrue(TEXT("An interrupted transition continues from where it was"), Out == Mid);

	TestFalse(TEXT("Reports the end"), Transition.Advance(0.5f, Out));
	TestTrue(TEXT("Ends exactly on the target"), Out == Red);
	TestFalse(TEXT("No longer active"), Transition.IsActive());

	// The Slate widget: nothing moves until time passes, and the timer is gone at the end.
	const TSharedRef<SPrismShape> Shape = SNew(SPrismShape);
	Shape->SetVisualState(Red);
	TestFalse(TEXT("Setting a state does not start a transition"), Shape->IsTransitioning());

	Shape->TransitionTo(Blue, MakeLinear(0.2f));
	TestTrue(TEXT("TransitionTo starts a transition"), Shape->IsTransitioning());
	TestTrue(TEXT("The old look is still shown"), HasFill(Shape->GetShape(), FLinearColor::Red));
	TestTrue(TEXT("The target is known"), Shape->GetTargetVisualState() == Blue);

	Shape->AdvanceTransition(0.1f);
	TestTrue(TEXT("Half way: the shape is in between"), HasFill(Shape->GetShape(), FLinearColor(0.5f, 0.f, 0.5f, 1.f)));
	TestTrue(TEXT("Half way: a render transform is set"), Shape->GetRenderTransform().IsSet());

	Shape->AdvanceTransition(0.2f);
	TestFalse(TEXT("The transition ends"), Shape->IsTransitioning());
	TestTrue(TEXT("The new look is shown"), Shape->GetVisualState() == Blue);

	Shape->TransitionTo(Blue, MakeLinear(0.2f));
	TestFalse(TEXT("Going to the look already shown starts nothing"), Shape->IsTransitioning());

	Shape->TransitionTo(Red, MakeLinear(0.f));
	TestTrue(TEXT("An instant transition applies at once"), !Shape->IsTransitioning() && Shape->GetVisualState() == Red);
	TestFalse(TEXT("Back at scale 1 the render transform is cleared"), Shape->GetRenderTransform().IsSet());

	// Content colour is handed down as the foreground colour.
	FPrismVisualState WithContent = Red;
	WithContent.bHasContentColor = true;
	WithContent.ContentColor = FLinearColor::Green;
	Shape->SetVisualState(WithContent);
	TestTrue(TEXT("Content colour becomes the foreground colour"), Shape->GetForegroundColor().IsColorSpecified()
		&& PrismTests::NearlyEqual(Shape->GetForegroundColor().GetSpecifiedColor(), FLinearColor::Green));
	Shape->SetVisualState(Red);
	TestFalse(TEXT("Without a content colour the foreground is inherited"), Shape->GetForegroundColor().IsColorSpecified());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismInteractiveLookTest, "PrismUI.Styles.InteractiveLook", PrismTests::Flags)
bool FPrismInteractiveLookTest::RunTest(const FString& Parameters)
{
	using namespace PrismInteractionTestsPrivate;

	const UPrismTheme* Theme = UPrismTheme::GetBuiltInTheme();
	const FPrismInteractiveLook& Primary = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Primary);

	FPrismVisualState State;
	Primary.Resolve(EPrismWidgetState::None, Theme, State);
	TestTrue(TEXT("Normal: primary fill"), HasFill(State.Shape, Theme->GetColor(TEXT("Primary"))));
	TestTrue(TEXT("Normal: content colour"), State.bHasContentColor && PrismTests::NearlyEqual(State.ContentColor, Theme->GetColor(TEXT("On.Primary"))));
	TestEqual(TEXT("Normal: no strokes"), State.Shape.Strokes.Num(), 0);
	TestEqual(TEXT("Normal: full size"), State.Scale, 1.f, 0.0001f);

	Primary.Resolve(EPrismWidgetState::Hovered, Theme, State);
	TestTrue(TEXT("Hovered: hover fill"), HasFill(State.Shape, Theme->GetColor(TEXT("Primary.Hover"))));
	TestEqual(TEXT("Hovered: what hover does not override stays"), State.Shape.CornerRadii.X, 8.f, 0.001f);

	// Later states win where they override the same thing, and add where they do not.
	Primary.Resolve(EPrismWidgetState::Hovered | EPrismWidgetState::Pressed, Theme, State);
	TestTrue(TEXT("Pressed wins over hovered"), HasFill(State.Shape, Theme->GetColor(TEXT("Primary.Pressed"))));
	TestTrue(TEXT("Pressed: slightly smaller"), State.Scale < 1.f);

	Primary.Resolve(EPrismWidgetState::Hovered | EPrismWidgetState::Focused, Theme, State);
	TestTrue(TEXT("Focus keeps the hover fill"), HasFill(State.Shape, Theme->GetColor(TEXT("Primary.Hover"))));
	TestTrue(TEXT("Focus adds a ring outside the shape"), State.Shape.Strokes.Num() == 1 && State.Shape.Strokes[0].Alignment == EPrismStrokeAlignment::Outside);

	Primary.Resolve(EPrismWidgetState::Disabled | EPrismWidgetState::Hovered | EPrismWidgetState::Pressed, Theme, State);
	TestFalse(TEXT("A disabled widget ignores hover and press"), HasFill(State.Shape, Theme->GetColor(TEXT("Primary.Pressed"))));
	TestTrue(TEXT("Disabled: disabled text colour"), PrismTests::NearlyEqual(State.ContentColor, Theme->GetColor(TEXT("Text.Disabled"))));
	TestEqual(TEXT("Disabled: not scaled"), State.Scale, 1.f, 0.0001f);

	const FPrismInteractiveLook& Outline = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Outline);
	Outline.Resolve(EPrismWidgetState::None, Theme, State);
	TestTrue(TEXT("Outline: a border and no fill"), State.Shape.Fills.Num() == 0 && State.Shape.Strokes.Num() == 1);
	Outline.Resolve(EPrismWidgetState::Focused, Theme, State);
	TestEqual(TEXT("Outline focused: the ring is added to the border"), State.Shape.Strokes.Num(), 2);
	Outline.Resolve(EPrismWidgetState::Selected | EPrismWidgetState::Focused, Theme, State);
	TestTrue(TEXT("Outline selected and focused: tinted, selected border plus ring"), State.Shape.Fills.Num() == 1 && State.Shape.Strokes.Num() == 2);

	// The same look against another theme gives that theme's colours.
	const UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	Primary.Resolve(EPrismWidgetState::None, Light, State);
	TestTrue(TEXT("Looks follow the theme"), HasFill(State.Shape, Light->GetColor(TEXT("Primary"))));

	// A new style asset starts as a working button.
	const UPrismButtonStyle* StyleDefaults = GetDefault<UPrismButtonStyle>();
	StyleDefaults->Look.Resolve(EPrismWidgetState::None, Theme, State);
	TestTrue(TEXT("A new button style is not empty"), HasFill(State.Shape, Theme->GetColor(TEXT("Primary"))));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStateShapeWidgetTest, "PrismUI.Widgets.StateShape", PrismTests::Flags)
bool FPrismStateShapeWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismInteractionTestsPrivate;

	UPrismStateShape* Widget = NewObject<UPrismStateShape>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismShape> Shape = Widget->GetSlateShape();
		if (!TestTrue(TEXT("The widget has a Slate shape"), Shape.IsValid()))
		{
			return false;
		}
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);

		TestTrue(TEXT("At rest: surface fill"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Surface"))));

		Widget->SetState(EPrismWidgetState::Hovered, true, /*bAnimate*/ false);
		TestTrue(TEXT("Hover without animation applies at once"), !Shape->IsTransitioning() && HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Surface.Hover"))));
		TestTrue(TEXT("The state is reported"), Widget->HasState(EPrismWidgetState::Hovered));

		Widget->SetState(EPrismWidgetState::Hovered, false);
		TestTrue(TEXT("Leaving hover animates"), Shape->IsTransitioning());
		Settle(Widget);
		TestTrue(TEXT("The animation ends at the resting look"), !Shape->IsTransitioning() && HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Surface"))));

		Widget->SetState(EPrismWidgetState::Hovered, false);
		TestFalse(TEXT("Setting the state it already has does nothing"), Shape->IsTransitioning());

		Widget->SetStates(static_cast<int32>(EPrismWidgetState::Focused), /*bAnimate*/ false);
		TestEqual(TEXT("Focus shows a ring"), Shape->GetShape().Strokes.Num(), 1);

		// A style asset replaces the widget's own looks.
		UPrismInteractiveStyle* Style = NewObject<UPrismInteractiveStyle>(GetTransientPackage());
		Style->Look = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Danger);
		Widget->SetStates(0, false);
		Widget->SetStyle(Style);
		TestTrue(TEXT("A style asset takes over"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Error"))));
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTextWidgetTest, "PrismUI.Widgets.Text", PrismTests::Flags)
bool FPrismTextWidgetTest::RunTest(const FString& Parameters)
{
	UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismText* Text = NewObject<UPrismText>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Text->TakeWidget();
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Text);
		TestEqual(TEXT("The text registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);

		// Body.Medium is 16 px, which is a Slate font size of 12.
		TestEqual(TEXT("Default style is Body.Medium"), Text->GetFont().Size, 12.f, 0.001f);
		TestTrue(TEXT("Colour comes from the theme"), Text->GetColorAndOpacity().IsColorSpecified()
			&& PrismTests::NearlyEqual(Text->GetColorAndOpacity().GetSpecifiedColor(), Theme->GetColor(TEXT("Text.Primary"))));

		Text->SetTypography(TEXT("Heading.Large"));
		TestEqual(TEXT("Heading.Large is 32 px"), Text->GetFont().Size, 24.f, 0.001f);

		Text->SetTypography(TEXT("Label.Small"));
		TestEqual(TEXT("Letter spacing comes with the style"), Text->GetFont().LetterSpacing, 20);

		Text->SetTypography(TEXT("No.Such.Style"));
		TestEqual(TEXT("An unknown style leaves the font alone"), Text->GetFont().Size, 9.f, 0.001f);

		Text->SetTextColor(FPrismColor(FName(TEXT("Error"))));
		TestTrue(TEXT("A custom colour token"), PrismTests::NearlyEqual(Text->GetColorAndOpacity().GetSpecifiedColor(), Theme->GetColor(TEXT("Error"))));

		// The same from a graph, without making a Prism Color first.
		Text->SetTextColorValue(FLinearColor::Green);
		TestTrue(TEXT("A fixed colour in one node"), PrismTests::NearlyEqual(Text->GetColorAndOpacity().GetSpecifiedColor(), FLinearColor::Green));
		Text->SetTextColorToken(TEXT("Success"), 0.5f);
		TestTrue(TEXT("A colour token in one node, with its opacity"), PrismTests::NearlyEqual(Text->GetColorAndOpacity().GetSpecifiedColor(), Theme->GetColor(TEXT("Success")).CopyWithNewOpacity(0.5f)));
		Text->SetTextColorToken(TEXT("Error"));

		Text->SetThemeOverride(Light);
		TestTrue(TEXT("The colour follows a theme override"), PrismTests::NearlyEqual(Text->GetColorAndOpacity().GetSpecifiedColor(), Light->GetColor(TEXT("Error"))));

		Text->SetColorMode(EPrismTextColorMode::Inherit);
		TestFalse(TEXT("Inherit uses the foreground colour"), Text->GetColorAndOpacity().IsColorSpecified());
	}
	Text->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the text"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);

	// Vertical alignment: plain text stays a bare text block (Prism's own); aligned text sits in the middle of a taller slot.
	UPrismText* Plain = NewObject<UPrismText>(GetTransientPackage());
	TestEqual(TEXT("Unaligned text has no wrapper"), Plain->TakeWidget()->GetType(), FName(TEXT("SPrismTextBlock")));
	Plain->ReleaseSlateResources(true);

	UPrismText* Centered = NewObject<UPrismText>(GetTransientPackage());
	Centered->SetText(FText::FromString(TEXT("Centered")));
	Centered->SetTextVerticalAlignment(VAlign_Center);
	{
		const TSharedRef<SWidget> Slate = Centered->TakeWidget();
		Slate->SlatePrepass(1.f);
		const float TextHeight = static_cast<float>(Slate->GetDesiredSize().Y);
		const float SlotHeight = TextHeight + 60.f;

		FArrangedChildren Children(EVisibility::Visible);
		Slate->ArrangeChildren(FGeometry::MakeRoot(FVector2f(200.f, SlotHeight), FSlateLayoutTransform()), Children);
		if (TestEqual(TEXT("Aligned text is wrapped once"), Children.Num(), 1))
		{
			TestEqual(TEXT("Centred: equal space above and below"), Children[0].Geometry.GetAbsolutePosition().Y, 30.f, 0.5f);
		}

		Centered->SetTextVerticalAlignment(VAlign_Bottom);
		Children.Empty();
		Slate->ArrangeChildren(FGeometry::MakeRoot(FVector2f(200.f, SlotHeight), FSlateLayoutTransform()), Children);
		if (Children.Num() == 1)
		{
			TestEqual(TEXT("Bottom: all the space above"), Children[0].Geometry.GetAbsolutePosition().Y, 60.f, 0.5f);
		}
	}
	Centered->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonWidgetTest, "PrismUI.Widgets.Button", PrismTests::Flags)
bool FPrismButtonWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismInteractionTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the button in"), World))
	{
		return false;
	}
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismButton* Button = CreateWidget<UPrismButton>(World, UPrismButton::StaticClass());
	if (!TestNotNull(TEXT("The button is created without a Blueprint"), Button))
	{
		return false;
	}

	UPrismStateShape* Background = Button->GetBackground();
	UPrismText* Label = Button->GetLabel();
	if (!TestNotNull(TEXT("The button builds its own background"), Background) || !TestNotNull(TEXT("The button builds its own label"), Label))
	{
		return false;
	}

	// CommonUI wraps the content in its internal button; that button must draw nothing itself.
	const UButton* RootButton = Cast<UButton>(Button->WidgetTree->RootWidget);
	TestNotNull(TEXT("CommonUI's root button wraps the content"), RootButton);

	{
		const TSharedRef<SWidget> Slate = Button->TakeWidget();
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Button);
		const TSharedPtr<SPrismShape> Shape = Background->GetSlateShape();
		if (!TestTrue(TEXT("The background has a Slate shape"), Shape.IsValid()))
		{
			return false;
		}

		if (RootButton)
		{
			TestTrue(TEXT("The root button draws no brush"), RootButton->GetStyle().Normal.DrawAs == ESlateBrushDrawType::NoDrawType
				&& RootButton->GetStyle().Hovered.DrawAs == ESlateBrushDrawType::NoDrawType);
		}

		Settle(Background);
		TestTrue(TEXT("Primary variant by default"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Primary"))));
		TestTrue(TEXT("The label says Button"), Label->GetText().ToString() == TEXT("Button"));
		TestEqual(TEXT("Medium size uses Label.Medium (14 px)"), Label->GetFont().Size, 10.5f, 0.001f);
		TestFalse(TEXT("The label follows the button's content colour"), Label->GetColorAndOpacity().IsColorSpecified());
		TestTrue(TEXT("The content colour reaches Slate"), PrismTests::NearlyEqual(Shape->GetForegroundColor().GetSpecifiedColor(), Theme->GetColor(TEXT("On.Primary"))));
		TestTrue(TEXT("Medium size is at least 40 high"), Background->GetSizeConstraints().bOverrideMinHeight && FMath::IsNearlyEqual(Background->GetSizeConstraints().MinHeight, 40.f));

		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("The desired height honours the minimum"), Slate->GetDesiredSize().Y >= 40.f);

		Button->SetVariant(EPrismButtonVariant::Danger);
		TestTrue(TEXT("Variant changes the look"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Error"))));

		Button->SetControlSize(EPrismControlSize::Large);
		TestTrue(TEXT("Large size is at least 48 high"), FMath::IsNearlyEqual(Background->GetSizeConstraints().MinHeight, 48.f));
		TestEqual(TEXT("Large size uses Label.Large (16 px)"), Label->GetFont().Size, 12.f, 0.001f);

		Button->SetLabelText(FText::FromString(TEXT("Play")));
		TestTrue(TEXT("SetLabelText reaches the label"), Label->GetText().ToString() == TEXT("Play"));

		// CommonUI state changes arrive through its own notifications.
		Button->SetIsEnabled(false);
		TestTrue(TEXT("Disabled is picked up from CommonUI"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Disabled));
		Settle(Background);
		TestTrue(TEXT("Disabled: disabled text colour"), PrismTests::NearlyEqual(Shape->GetForegroundColor().GetSpecifiedColor(), Theme->GetColor(TEXT("Text.Disabled"))));

		Button->SetIsEnabled(true);
		TestFalse(TEXT("Enabled again"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Disabled));

		Button->SetVariant(EPrismButtonVariant::Secondary);
		Button->SetIsSelectable(true);
		Button->SetIsSelected(true);
		TestTrue(TEXT("Selected is picked up from CommonUI"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Selected));
		Settle(Background);
		TestTrue(TEXT("Selected: primary fill"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Primary"))));
		// SetIsSelected(false) is ignored by CommonUI unless the button is toggleable; ClearSelection always deselects.
		Button->ClearSelection();
		TestFalse(TEXT("Deselected is picked up from CommonUI"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Selected));
		Settle(Background);
		TestTrue(TEXT("Deselected: secondary fill"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Secondary"))));

		// A style asset replaces variant and size.
		UPrismButtonStyle* Style = NewObject<UPrismButtonStyle>(GetTransientPackage());
		Style->Look = PrismBuiltInStyles::GetButtonLook(EPrismButtonVariant::Danger);
		Style->MinHeight = FPrismScalar(64.f);
		Style->LabelTypography = TEXT("Heading.Small");
		Button->SetPrismStyle(Style);
		TestTrue(TEXT("Style asset: look"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Error"))));
		TestTrue(TEXT("Style asset: height"), FMath::IsNearlyEqual(Background->GetSizeConstraints().MinHeight, 64.f));
		TestEqual(TEXT("Style asset: label style (20 px)"), Label->GetFont().Size, 15.f, 0.001f);
		Button->SetPrismStyle(nullptr);

		// A theme set on the button reaches the widgets inside it.
		UPrismTheme* Light = UPrismTheme::GetBuiltInLightTheme();
		Button->SetThemeOverride(Light);
		TestTrue(TEXT("The background resolves the button's theme"), FPrismThemeRegistry::ResolveTheme(Background) == Light);
		TestTrue(TEXT("The look follows the theme override"), HasFill(Shape->GetShape(), Light->GetColor(TEXT("Secondary"))));
	}

	Button->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters button, background and label"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

#endif
