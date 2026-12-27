#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Slate/SPrismSlider.h"
#include "Slate/SPrismSliderFrame.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/Text/STextBlock.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismSlider.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSliderSlateTest, "PrismUI.Slider.Slate", PrismTests::Flags)
bool FPrismSliderSlateTest::RunTest(const FString& Parameters)
{
	// A 216 px slider with a 16 px thumb: the thumb's centre travels 200 px, from x = 8 to x = 208.
	FPrismSliderLayout Layout;
	const FVector2f Size(216.f, 16.f);

	TestEqual(TEXT("The left end is 0"), SPrismSlider::ValueFromPosition(Layout, Size, FVector2f(8.f, 8.f)), 0.f, 0.0001f);
	TestEqual(TEXT("The middle is a half"), SPrismSlider::ValueFromPosition(Layout, Size, FVector2f(108.f, 8.f)), 0.5f, 0.0001f);
	TestEqual(TEXT("The right end is 1"), SPrismSlider::ValueFromPosition(Layout, Size, FVector2f(208.f, 8.f)), 1.f, 0.0001f);
	TestEqual(TEXT("Past the end is still 1"), SPrismSlider::ValueFromPosition(Layout, Size, FVector2f(500.f, 8.f)), 1.f, 0.0001f);
	TestTrue(TEXT("The thumb's centre for a half"), SPrismSlider::ThumbCenterFromValue(Layout, Size, 0.5f).Equals(FVector2f(108.f, 8.f), 0.01f));

	// Vertical: the value grows upwards.
	FPrismSliderLayout Vertical;
	Vertical.Orientation = Orient_Vertical;
	const FVector2f VerticalSize(16.f, 216.f);
	TestEqual(TEXT("Vertical: the bottom is 0"), SPrismSlider::ValueFromPosition(Vertical, VerticalSize, FVector2f(8.f, 208.f)), 0.f, 0.0001f);
	TestEqual(TEXT("Vertical: the top is 1"), SPrismSlider::ValueFromPosition(Vertical, VerticalSize, FVector2f(8.f, 8.f)), 1.f, 0.0001f);
	TestTrue(TEXT("Vertical: the thumb's centre for a quarter"), SPrismSlider::ThumbCenterFromValue(Vertical, VerticalSize, 0.25f).Equals(FVector2f(8.f, 158.f), 0.01f));

	TestEqual(TEXT("Snapping rounds to the nearest step"), SPrismSlider::Snap(0.37f, 0.25f), 0.25f, 0.0001f);
	TestEqual(TEXT("Snapping never passes the end"), SPrismSlider::Snap(0.95f, 0.3f), 0.9f, 0.0001f);
	TestEqual(TEXT("No step leaves the value alone"), SPrismSlider::Snap(0.37f, 0.f), 0.37f, 0.0001f);

	int32 ChangeCount = 0;
	float LastValue = -1.f;
	const TSharedRef<SPrismSlider> Slider = SNew(SPrismSlider)
		.OnValueChanged_Lambda([&ChangeCount, &LastValue](float InValue) { ++ChangeCount; LastValue = InValue; });

	Slider->SetValue(0.5f);
	TestEqual(TEXT("The value is set"), Slider->GetValue(), 0.5f, 0.0001f);
	TestEqual(TEXT("Setting the value from code is not reported"), ChangeCount, 0);

	// A key press moves by the key step when there is no step.
	Slider->SetKeyStep(0.1f);
	TestTrue(TEXT("A step forward moves the value"), Slider->StepBy(1));
	TestEqual(TEXT("...by the key step"), Slider->GetValue(), 0.6f, 0.0001f);
	TestTrue(TEXT("...and is reported as the user's change"), ChangeCount == 1 && FMath::IsNearlyEqual(LastValue, 0.6f));

	Slider->SetStep(0.25f);
	TestEqual(TEXT("Setting a step snaps the current value"), Slider->GetValue(), 0.5f, 0.0001f);
	Slider->StepBy(-1);
	TestEqual(TEXT("With a step, a key press moves one step"), Slider->GetValue(), 0.25f, 0.0001f);

	Slider->SetValue(1.f);
	const int32 CountAtEnd = ChangeCount;
	TestFalse(TEXT("At the end of the range a step does nothing"), Slider->StepBy(1));
	TestEqual(TEXT("...and reports nothing"), ChangeCount, CountAtEnd);

	Slider->SetLayout(Layout);
	Slider->SlatePrepass(1.f);
	TestTrue(TEXT("Horizontal: length by thumb height"), Slider->GetDesiredSize().Equals(FVector2D(200.0, 16.0), 0.01f));

	// The owner can mark a press as accept (CommonUI's gamepad accept arrives as a click on the centre) and take keys.
	bool bAcceptPress = true;
	bool bOwnerTakesKeys = true;
	int32 OwnerKeyCount = 0;
	const TSharedRef<SPrismSlider> Owned = SNew(SPrismSlider)
		.IsAcceptPress_Lambda([&bAcceptPress]() { return bAcceptPress; })
		.OnOwnerKeyDown_Lambda([&bOwnerTakesKeys, &OwnerKeyCount](const FKeyEvent&) { ++OwnerKeyCount; return bOwnerTakesKeys; });
	Owned->SetLayout(Layout);
	Owned->SetStep(0.f);
	Owned->SetKeyStep(0.1f);
	Owned->SetValue(0.f);
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(Size), FSlateLayoutTransform());
	const FPointerEvent PressAtCentre(0, FVector2D(108.0, 8.0), FVector2D(108.0, 8.0), TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState());

	const FKeyEvent Right(EKeys::Right, FModifierKeysState(), 0, false, 0, 0);
	const FKeyEvent Enter(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);

	TestTrue(TEXT("The value keys start on"), Owned->AreValueKeysActive());
	TestTrue(TEXT("An accept press is taken"), Owned->OnMouseButtonDown(Geometry, PressAtCentre).IsEventHandled());
	TestEqual(TEXT("...without moving the value"), Owned->GetValue(), 0.f, 0.0001f);
	TestFalse(TEXT("...or starting a drag"), Owned->IsDragging());
	TestFalse(TEXT("...and switches the value keys off"), Owned->AreValueKeysActive());
	bOwnerTakesKeys = false;
	// Slate's own handling of a direction key on a focusable widget is a reply that asks to navigate that way.
	TestTrue(TEXT("With the value keys off, right navigates"), Owned->OnKeyDown(Geometry, Right).GetNavigationType() == EUINavigation::Right);
	TestEqual(TEXT("...and the value stays"), Owned->GetValue(), 0.f, 0.0001f);
	TestTrue(TEXT("Enter is accept and is taken"), Owned->OnKeyDown(Geometry, Enter).IsEventHandled());
	TestTrue(TEXT("...and switches the value keys back on"), Owned->AreValueKeysActive());
	const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
	TestTrue(TEXT("Back while setting the value is taken"), Owned->OnKeyDown(Geometry, Escape).IsEventHandled());
	TestFalse(TEXT("...and switches the value keys off"), Owned->AreValueKeysActive());
	TestFalse(TEXT("Back with the value keys off is left to the screen"), Owned->OnKeyDown(Geometry, Escape).IsEventHandled());
	Owned->ToggleValueKeys();
	Owned->SetBackEndsAdjusting(false);
	TestFalse(TEXT("Where Back does not end setting the value, the screen gets it at once"), Owned->OnKeyDown(Geometry, Escape).IsEventHandled());
	TestTrue(TEXT("...and the value keys stay on"), Owned->AreValueKeysActive());
	bOwnerTakesKeys = true;

	bAcceptPress = false;
	Owned->OnMouseButtonDown(Geometry, PressAtCentre);
	TestEqual(TEXT("A real press brings the thumb there"), Owned->GetValue(), 0.5f, 0.0001f);
	TestTrue(TEXT("...and leaves the value keys alone"), Owned->AreValueKeysActive());
	Owned->OnMouseButtonUp(Geometry, PressAtCentre);
	OwnerKeyCount = 0;

	TestTrue(TEXT("A key the owner takes is handled"), Owned->OnKeyDown(Geometry, Right).IsEventHandled());
	TestTrue(TEXT("...and does not also move the value"), OwnerKeyCount == 1 && FMath::IsNearlyEqual(Owned->GetValue(), 0.5f));
	bOwnerTakesKeys = false;
	Owned->OnKeyDown(Geometry, Right);
	TestEqual(TEXT("A key the owner leaves moves the value as usual"), Owned->GetValue(), 0.6f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSliderWidgetTest, "PrismUI.Widgets.Slider", PrismTests::Flags)
bool FPrismSliderWidgetTest::RunTest(const FString& Parameters)
{
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismSlider* Widget = NewObject<UPrismSlider>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismSlider> Slider = Widget->GetSlateSlider();
		if (!TestTrue(TEXT("The widget has a Slate slider"), Slider.IsValid()))
		{
			return false;
		}
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);
		TestEqual(TEXT("The slider registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);

		const FPrismShapeDesc& Thumb = Slider->GetThumbState().Shape;
		TestTrue(TEXT("The thumb is the primary colour"), Thumb.Fills.Num() == 1 && PrismTests::NearlyEqual(Thumb.Fills[0].Color, Theme->GetColor(TEXT("Primary"))));

		// The widget's range is mapped to Slate's 0..1.
		Widget->SetRange(0.f, 100.f);
		Widget->SetValue(25.f);
		TestEqual(TEXT("A quarter of the range"), Slider->GetValue(), 0.25f, 0.0001f);
		TestEqual(TEXT("Normalised value"), Widget->GetNormalizedValue(), 0.25f, 0.0001f);

		Widget->SetValue(500.f);
		TestEqual(TEXT("Values are clamped to the range"), Widget->GetValue(), 100.f, 0.001f);

		Widget->SetStepSize(10.f);
		Widget->SetValue(37.f);
		TestEqual(TEXT("Values snap to the step"), Widget->GetValue(), 40.f, 0.001f);

		// What the user does in Slate comes back in the widget's range.
		Slider->StepBy(1);
		TestEqual(TEXT("A key press moves one step of the widget's range"), Widget->GetValue(), 50.f, 0.001f);

		// Reset goes back to Default Value, snapped to the step like any other value.
		if (FFloatProperty* DefaultProperty = FindFProperty<FFloatProperty>(UPrismSlider::StaticClass(), TEXT("DefaultValue")))
		{
			DefaultProperty->SetPropertyValue_InContainer(Widget, 30.f);
		}
		Widget->ResetToDefault();
		TestEqual(TEXT("Reset goes to Default Value"), Widget->GetValue(), 30.f, 0.001f);
		TestEqual(TEXT("...and Slate shows it"), Slider->GetValue(), 0.3f, 0.0001f);

		// Show Changed: another value than the default has its own fill and thumb, whoever set it.
		const FLinearColor Plain = Theme->GetColor(TEXT("Primary"));
		const FLinearColor Changed = Theme->GetColor(TEXT("Warning"));
		const auto ShowsFill = [&Slider](const FLinearColor& Color) { return PrismTests::NearlyEqual(Slider->GetFillShape().Fills[0].Color, Color); };
		Widget->SetValue(60.f);
		TestTrue(TEXT("Off: a changed value looks like any other"), Widget->IsChangedFromDefault() && ShowsFill(Plain) && !EnumHasAnyFlags(Widget->GetStateFlags(), EPrismWidgetState::Selected));
		FPrismSliderLook ChangedLook = Widget->GetEffectiveLook();
		ChangedLook.bShowChanged = true;
		Widget->SetLook(ChangedLook);
		TestTrue(TEXT("On: the fill shows it"), ShowsFill(Changed));
		Slider->AdvanceThumbTransition(10.f);
		TestTrue(TEXT("...and so does the thumb"), PrismTests::NearlyEqual(Slider->GetThumbState().Shape.Fills[0].Color, Changed));
		Widget->ResetToDefault();
		Slider->AdvanceThumbTransition(10.f);
		TestTrue(TEXT("Back at the default both are plain"), ShowsFill(Plain) && PrismTests::NearlyEqual(Slider->GetThumbState().Shape.Fills[0].Color, Plain));
		Widget->SetDefaultValue(34.f);
		TestTrue(TEXT("A default between two steps is the step it snaps to"), ShowsFill(Plain));
		Widget->SetDefaultValue(80.f);
		TestTrue(TEXT("Another default counts at once"), ShowsFill(Changed));
		Widget->SetDefaultValue(30.f);

		// Without steps a hand never finds the default by itself.
		Widget->SetStepSize(0.f);
		Widget->SetDefaultValue(50.f);
		Widget->SetValue(53.f);
		TestTrue(TEXT("Near the default is not the default"), ShowsFill(Changed));
		Slider->StepBy(-1);
		TestTrue(TEXT("A key press stops at it"), Widget->GetValue() == 50.f && ShowsFill(Plain));
		Slider->StepBy(-1);
		TestTrue(TEXT("...and the next one goes on"), Widget->GetValue() < 49.f && ShowsFill(Changed));
		const FPrismSliderLayout Layout;
		const FVector2f Size(200.f, 16.f);
		const FVector2f Middle = SPrismSlider::ThumbCenterFromValue(Layout, Size, 0.5f);
		const auto Dragged = [&](float Away) { return SPrismSlider::CatchNotch(Layout, Size, SPrismSlider::ValueFromPosition(Layout, Size, Middle + FVector2f(Away, 0.f)), 0.5f); };
		TestTrue(TEXT("A drag near it takes it"), Dragged(3.f) == 0.5f && Dragged(-3.f) == 0.5f);
		TestTrue(TEXT("...and one further away does not"), Dragged(6.f) > 0.5f && Dragged(-6.f) < 0.5f);
		const FPrismSliderLook& Shown = Widget->GetEffectiveLook();
		const auto PressAt = [&](float Away)
		{
			const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(200.f, Shown.ThumbSize.Y), FSlateLayoutTransform());
			const FVector2D Pointer(100.0 + Away, Shown.ThumbSize.Y * 0.5);
			Slider->OnMouseButtonDown(Geometry, FPointerEvent(0, Pointer, Pointer, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
			Slider->OnMouseCaptureLost(FCaptureLostEvent(0, 0));
		};
		PressAt(20.f);
		TestTrue(TEXT("The mouse away from the default: changed"), Widget->GetValue() > 50.f && ShowsFill(Changed));
		PressAt(2.f);
		TestTrue(TEXT("The mouse close to it: the default, and it shows"), Widget->GetValue() == 50.f && ShowsFill(Plain));
		Widget->SetStepSize(10.f);
		Widget->SetDefaultValue(30.f);
		Widget->ResetToDefault();

		Widget->SetIsEnabled(false);
		TestTrue(TEXT("Disabled is a state"), EnumHasAnyFlags(Widget->GetStateFlags(), EPrismWidgetState::Disabled));
		Slider->AdvanceThumbTransition(10.f);
		TestTrue(TEXT("Disabled: the thumb turns grey"), PrismTests::NearlyEqual(Slider->GetThumbState().Shape.Fills[0].Color, Theme->GetColor(TEXT("Border.Strong"))));
		Widget->SetIsEnabled(true);
		Slider->AdvanceThumbTransition(10.f);

		UPrismSliderStyle* Style = NewObject<UPrismSliderStyle>(GetTransientPackage());
		Style->Look.ThumbSize = FVector2D(24.0, 24.0);
		Widget->SetStyle(Style);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A style asset takes over"), Slate->GetDesiredSize().Equals(FVector2D(200.0, 24.0), 0.01f));
	}
	Widget->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the slider"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

namespace PrismSliderTestsPrivate
{
	template <typename PropertyType, typename ValueType>
	void SetProperty(UObject* Object, const TCHAR* Name, const ValueType& InValue)
	{
		if (PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), Name))
		{
			Property->SetPropertyValue_InContainer(Object, InValue);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSliderValueTextTest, "PrismUI.Widgets.SliderValueText", PrismTests::Flags)
bool FPrismSliderValueTextTest::RunTest(const FString& Parameters)
{
	using namespace PrismSliderTestsPrivate;

	// A 0..1 slider shown as a percentage.
	UPrismSlider* Widget = NewObject<UPrismSlider>(GetTransientPackage());
	SetProperty<FFloatProperty>(Widget, TEXT("ValueMultiplier"), 100.f);
	SetProperty<FIntProperty>(Widget, TEXT("ValueDecimals"), 0);
	SetProperty<FTextProperty>(Widget, TEXT("ValueFormat"), FText::FromString(TEXT("{Value}%")));
	Widget->SetValue(0.5f);
	TestEqual(TEXT("The value as shown: multiplied, rounded, in its format"), Widget->GetValueText().ToString(), FString(TEXT("50%")));
	Widget->SetValue(0.125f);
	TestEqual(TEXT("...halves round away from zero"), Widget->GetValueText().ToString(), FString(TEXT("13%")));
	Widget->SetValue(0.5f);

	FPrismSliderLook Look;
	Look.ValuePosition = EPrismSliderValuePosition::Right;
	Widget->SetLook(Look);
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismSliderFrame> Frame = Widget->GetSlateFrame();
		const TSharedPtr<SPrismSlider> Slider = Widget->GetSlateSlider();
		if (!TestTrue(TEXT("The widget has a frame around its slider"), Frame.IsValid() && Slider.IsValid()))
		{
			return false;
		}
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);
		const float Gap = Theme->GetNumber(TEXT("Spacing.2"));
		const FVector2f Room = Frame->GetValueLayout().Size;
		TestEqual(TEXT("The label shows the value"), Frame->GetLabel()->GetText().ToString(), FString(TEXT("50%")));
		const FReply FocusReply = Frame->OnFocusReceived(FGeometry(), FFocusEvent(EFocusCause::Navigation, 0));
		TestTrue(TEXT("Focus given to the frame goes on to the slider"), Frame->SupportsKeyboardFocus() && FocusReply.GetUserFocusRecepient() == Slider);

		// Room for the widest value: even 100% fits, so the slider does not move as the digits change.
		FPrismResolvedTypography Typography;
		Theme->ResolveTypography(TEXT("Body.Medium"), Typography);
		const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		TestTrue(TEXT("The room fits the widest end of the range"), FontMeasure->Measure(TEXT("100%"), Typography.Font).X <= Room.X && Room.Y > 0.f);

		Slate->SlatePrepass(1.f);
		const FVector2f Desired(Slate->GetDesiredSize());
		TestTrue(TEXT("Right: the slider's length, the gap and the room"), FMath::IsNearlyEqual(Desired.X, 200.f + Gap + Room.X, 0.01f));
		FVector2f SliderPosition, SliderSize, ValuePosition;
		Frame->ComputeRects(Desired, SliderPosition, SliderSize, ValuePosition);
		TestTrue(TEXT("...the slider keeps its length"), FMath::IsNearlyEqual(SliderSize.X, 200.f, 0.01f) && SliderPosition.X == 0.f);
		TestEqual(TEXT("...and the value ends at the right edge"), ValuePosition.X + Room.X, Desired.X, 0.01f);

		// Above the thumb: over its centre, kept inside the frame at the ends.
		Look.ValuePosition = EPrismSliderValuePosition::AboveThumb;
		Widget->SetLook(Look);
		Slate->SlatePrepass(1.f);
		const FVector2f AboveSize(Slate->GetDesiredSize());
		TestTrue(TEXT("Above Thumb: the text's height and the gap over the slider"), FMath::IsNearlyEqual(AboveSize.Y, 16.f + Gap + Room.Y, 0.01f));
		Frame->ComputeRects(AboveSize, SliderPosition, SliderSize, ValuePosition);
		const float ThumbX = SliderPosition.X + SPrismSlider::ThumbCenterFromValue(Slider->GetLayout(), SliderSize, Slider->GetValue()).X;
		TestEqual(TEXT("...centred on the thumb"), ValuePosition.X + Room.X * 0.5f, ThumbX, 0.01f);
		TestTrue(TEXT("...under the text"), FMath::IsNearlyEqual(SliderPosition.Y, Room.Y + Gap, 0.01f));
		Widget->SetValue(0.f);
		Frame->ComputeRects(AboveSize, SliderPosition, SliderSize, ValuePosition);
		TestEqual(TEXT("...and inside the frame at the start of the range"), ValuePosition.X, 0.f);
		Widget->SetValue(0.5f);

		// Typing: off by default, so Enter stays accept.
		const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(200.f, 16.f), FSlateLayoutTransform());
		const FKeyEvent Enter(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);
		const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
		TestFalse(TEXT("Text entry is off by default"), Frame->BeginEdit(0, EFocusCause::Navigation));
		Slider->OnKeyDown(Geometry, Enter);
		TestFalse(TEXT("...and Enter switches the value keys, as before"), Slider->AreValueKeysActive());
		Slider->ToggleValueKeys();

		SetProperty<FBoolProperty>(Widget, TEXT("bAllowTextEntry"), true);
		Widget->SynchronizeProperties();
		TestTrue(TEXT("With text entry on, Enter is taken"), Slider->OnKeyDown(Geometry, Enter).IsEventHandled());
		TestTrue(TEXT("...and starts typing"), Frame->IsEditing() && Slider->AreValueKeysActive());
		TestEqual(TEXT("...from the number as shown, without its format"), Frame->GetEditor()->GetText().ToString(), FString(TEXT("50")));
		Frame->GetEditor()->SetText(FText::FromString(TEXT("75")));
		Frame->EndEdit(/*bKeep*/ true);
		TestEqual(TEXT("What was typed is divided back into the range"), Widget->GetValue(), 0.75f, 0.0001f);
		TestEqual(TEXT("...and shown"), Frame->GetLabel()->GetText().ToString(), FString(TEXT("75%")));

		Frame->BeginEdit(0, EFocusCause::Navigation);
		Frame->GetEditor()->SetText(FText::FromString(TEXT("10")));
		TestTrue(TEXT("Escape is taken by the text box"), StaticCastSharedPtr<SWidget>(Frame->GetEditor())->OnKeyDown(Geometry, Escape).IsEventHandled());
		TestTrue(TEXT("...ends typing at once and drops the text"), !Frame->IsEditing() && FMath::IsNearlyEqual(Widget->GetValue(), 0.75f));

		Frame->BeginEdit(0, EFocusCause::Navigation);
		Frame->GetEditor()->SetText(FText::FromString(TEXT("25,5")));
		Frame->EndEdit(/*bKeep*/ true);
		TestEqual(TEXT("A comma is a decimal separator too"), Widget->GetValue(), 0.255f, 0.0001f);
		Frame->BeginEdit(0, EFocusCause::Navigation);
		Frame->GetEditor()->SetText(FText::FromString(TEXT("-")));
		Frame->EndEdit(/*bKeep*/ true);
		TestEqual(TEXT("Something that is not a number keeps the value"), Widget->GetValue(), 0.255f, 0.0001f);
		Frame->BeginEdit(0, EFocusCause::Navigation);
		Frame->GetEditor()->SetText(FText::FromString(TEXT("400")));
		Frame->EndEdit(/*bKeep*/ true);
		TestEqual(TEXT("A typed value is clamped to the range"), Widget->GetValue(), 1.f, 0.0001f);

		TestTrue(TEXT("Digits, signs and separators can be typed"), SPrismSliderFrame::IsTypedCharValid(TEXT('7')) && SPrismSliderFrame::IsTypedCharValid(TEXT('-'))
			&& SPrismSliderFrame::IsTypedCharValid(TEXT(',')) && SPrismSliderFrame::IsTypedCharValid(TEXT('.')));
		TestFalse(TEXT("...letters cannot"), SPrismSliderFrame::IsTypedCharValid(TEXT('a')));

		Widget->SetIsEnabled(false);
		TestFalse(TEXT("A disabled slider cannot be typed into"), Frame->BeginEdit(0, EFocusCause::Navigation));
		Widget->SetIsEnabled(true);
		Look.ValuePosition = EPrismSliderValuePosition::None;
		Widget->SetLook(Look);
		TestFalse(TEXT("Nor one without a value text"), Frame->BeginEdit(0, EFocusCause::Navigation));
		TestTrue(TEXT("...whose label is hidden"), Frame->GetLabel()->GetVisibility() == EVisibility::Collapsed);
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

#endif
