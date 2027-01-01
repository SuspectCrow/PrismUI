// A Prism Number Box without a screen: its numbers, its steps and how they are written and read.

#include "Core/PrismNumberText.h"
#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Misc/AutomationTest.h"
#include "Slate/SPrismNumberBox.h"
#include "Slate/SPrismNumberButton.h"
#include "Tests/PrismNumberBoxTestListener.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismNumberBox.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismNumberBoxTestsPrivate
{
	struct FTestBox
	{
		FTestBox()
			: Widget(NewObject<UPrismNumberBox>())
			, Listener(NewObject<UPrismNumberBoxTestListener>())
		{
			Widget->OnValueChanged.AddDynamic(Listener.Get(), &UPrismNumberBoxTestListener::HandleChanged);
			Widget->OnValueCommitted.AddDynamic(Listener.Get(), &UPrismNumberBoxTestListener::HandleCommitted);
			Slate = Widget->TakeWidget();
		}

		~FTestBox() { Widget->ReleaseSlateResources(true); }

		SPrismNumberBox& GetSlate() const { return *Widget->GetSlateNumberBox(); }

		void Down(const FKey& Pressed, bool bRepeat = false) const
		{
			GetSlate().OnKeyDown(FGeometry(), FKeyEvent(Pressed, FModifierKeysState(), 0, bRepeat, 0, 0));
		}

		void Up(const FKey& Released) const
		{
			GetSlate().OnKeyUp(FGeometry(), FKeyEvent(Released, FModifierKeysState(), 0, false, 0, 0));
		}

		void Press(const FKey& Pressed) const
		{
			Down(Pressed);
			Up(Pressed);
		}

		/** Turns a limit off, which only the designer can. */
		void SetFlag(const TCHAR* Name, bool bValue) const
		{
			FindFProperty<FBoolProperty>(UPrismNumberBox::StaticClass(), Name)->SetPropertyValue_InContainer(Widget.Get(), bValue);
			Widget->SynchronizeProperties();
		}

		TStrongObjectPtr<UPrismNumberBox> Widget;
		TStrongObjectPtr<UPrismNumberBoxTestListener> Listener;
		TSharedPtr<SWidget> Slate;
	};

	/** The player's language, for as long as this exists. */
	struct FScopedCulture
	{
		explicit FScopedCulture(const TCHAR* Name) { FInternationalization::Get().SetCurrentCulture(Name); }
		~FScopedCulture() { FInternationalization::Get().RestoreCultureState(Before); }
		FInternationalization::FCultureStateSnapshot Before = []
		{
			FInternationalization::FCultureStateSnapshot Snapshot;
			FInternationalization::Get().BackupCultureState(Snapshot);
			return Snapshot;
		}();
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNumberTextTest, "PrismUI.NumberBox.ReadAndWrite", PrismTests::Flags)

bool FPrismNumberTextTest::RunTest(const FString& Parameters)
{
	using namespace PrismNumberBoxTestsPrivate;
	const auto Read = [](const TCHAR* Text, bool bDecimals) -> FString
	{
		double Number = 0.0;
		return PrismNumberText::Parse(Text, bDecimals, Number) ? FString::SanitizeFloat(Number, 0) : TEXT("no");
	};
	{
		const FScopedCulture English(TEXT("en"));
		TestEqual(TEXT("A point is the decimal separator"), Read(TEXT("0.5"), true), FString(TEXT("0.5")));
		TestEqual(TEXT("... and so is a comma"), Read(TEXT(" 0,5 "), true), FString(TEXT("0.5")));
		TestEqual(TEXT("A pasted whole number may be grouped"), Read(TEXT("12,500"), false), FString(TEXT("12500")));
		TestEqual(TEXT("... more than once"), Read(TEXT("1,012,500"), false), FString(TEXT("1012500")));
		TestEqual(TEXT("A sign"), Read(TEXT("-7"), false), FString(TEXT("-7")));
		TestEqual(TEXT("Nothing is no number"), Read(TEXT(""), false), FString(TEXT("no")));
		TestEqual(TEXT("... nor is a sign alone"), Read(TEXT("-"), false), FString(TEXT("no")));
		TestEqual(TEXT("... nor are words"), Read(TEXT("abc"), false), FString(TEXT("no")));
		TestEqual(TEXT("A pasted number with words after it is the number"), Read(TEXT("12 gold"), false), FString(TEXT("12")));
		TestEqual(TEXT("Written grouped"), PrismNumberText::Format(12500.0, 0, true).ToString(), FString(TEXT("12,500")));
		TestEqual(TEXT("Written with its digits after the point"), PrismNumberText::Format(0.5, 2, true).ToString(), FString(TEXT("0.50")));
	}
	{
		const FScopedCulture Turkish(TEXT("tr"));
		TestEqual(TEXT("Turkish writes a comma"), PrismNumberText::Format(12500.5, 1, true).ToString(), FString(TEXT("12.500,5")));
		TestEqual(TEXT("... and groups with a point"), Read(TEXT("12.500"), false), FString(TEXT("12500")));
		TestEqual(TEXT("... but reads either as the decimal separator"), Read(TEXT("0.5"), true), FString(TEXT("0.5")));
	}
	TestTrue(TEXT("A separator can be typed into a number with decimals"), PrismNumberText::IsTypedCharValid(TEXT(','), true));
	TestFalse(TEXT("... not into a whole one"), PrismNumberText::IsTypedCharValid(TEXT(','), false));
	TestFalse(TEXT("A letter never can"), PrismNumberText::IsTypedCharValid(TEXT('e'), true));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNumberBoxValueTest, "PrismUI.NumberBox.Value", PrismTests::Flags)

bool FPrismNumberBoxValueTest::RunTest(const FString& Parameters)
{
	using namespace PrismNumberBoxTestsPrivate;
	const FScopedCulture English(TEXT("en"));
	FTestBox Box;
	UPrismNumberBox& Widget = *Box.Widget;

	Widget.SetRange(1.0, 360.0);
	TestEqual(TEXT("A range moves the number inside"), Widget.GetValue(), 1.0);
	Widget.SetValue(999.0);
	TestEqual(TEXT("A number above the limit is the limit"), Widget.GetValue(), 360.0);
	Widget.SetValue(12.4);
	TestEqual(TEXT("A number between two steps is the nearest one"), Widget.GetValue(), 12.0);
	AddExpectedMessage(TEXT("Result=NotANumber"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Widget.SetValue(std::numeric_limits<double>::quiet_NaN());
	TestEqual(TEXT("What is no number changes nothing"), Widget.GetValue(), 12.0);
	TestEqual(TEXT("Code is not the player: no event"), Box.Listener->Take(), FString());

	Box.Press(EKeys::Right);
	Box.Press(EKeys::Left);
	Box.Press(EKeys::Gamepad_DPad_Left);
	TestEqual(TEXT("A press is a step, and done when it is let go"), Box.Listener->Take(), FString(TEXT("13, done 13, 12, done 12, 11, done 11")));
	Box.Press(EKeys::PageUp);
	Box.Press(EKeys::PageUp);
	Box.Press(EKeys::PageDown);
	TestEqual(TEXT("Page Up and Page Down go to round numbers"), Box.Listener->Take(), FString(TEXT("20, done 20, 30, done 30, 20, done 20")));
	Box.Press(EKeys::End);
	Box.Press(EKeys::Right);
	Box.Press(EKeys::Home);
	Box.Press(EKeys::Left);
	TestEqual(TEXT("End and Home go to the limits, and nothing goes past them"), Box.Listener->Take(), FString(TEXT("360, done 360, 1, done 1")));
	TestTrue(TEXT("At the lowest number the minus fades"), Box.GetSlate().GetButton(false)->IsAtLimit());
	TestFalse(TEXT("... and the plus does not"), Box.GetSlate().GetButton(true)->IsAtLimit());

	// Steps that the limits do not stand on.
	Widget.SetRange(1.0, 12.0);
	Widget.SetSteps(5.0, 0.0);
	Widget.SetValue(1.0);
	Box.Listener->Take();
	for (int32 Step = 0; Step < 4; ++Step)
	{
		Box.Press(EKeys::Right);
	}
	TestEqual(TEXT("From one limit over the steps to the other"), Box.Listener->Take(), FString(TEXT("5, done 5, 10, done 10, 12, done 12")));
	Box.Press(EKeys::Left);
	TestEqual(TEXT("... and back onto the steps"), Widget.GetValue(), 10.0);

	// A large step that is no multiple of the step must still lead on.
	Widget.SetRange(0.0, 100.0);
	Widget.SetSteps(4.0, 10.0);
	Widget.SetValue(0.0);
	Box.Listener->Take();
	Box.Press(EKeys::PageUp);
	Box.Press(EKeys::PageUp);
	TestEqual(TEXT("A large step takes the step's numbers"), Box.Listener->Take(), FString(TEXT("12, done 12, 24, done 24")));

	// 0.05 has no exact value in the computer.
	Widget.SetRange(0.05, 5.0);
	Widget.SetValueFormat(INVTEXT("{Value}x"), 2);
	Widget.SetSteps(0.05, 0.5);
	Widget.SetValue(0.05);
	for (int32 Step = 0; Step < 2; ++Step)
	{
		Box.Press(EKeys::Right);
	}
	TestTrue(TEXT("Three times 0.05 is exactly 0.15"), Widget.GetValue() == 0.15);
	Widget.SetValue(0.35f);
	TestTrue(TEXT("A float of a view model is the number it stands for"), Widget.GetValue() == 0.35);
	TestEqual(TEXT("The text has the format around it"), Widget.GetValueText().ToString(), FString(TEXT("0.35x")));
	Box.Press(EKeys::PageUp);
	TestTrue(TEXT("A large step to a half"), Widget.GetValue() == 0.5);

	// No step: what the decimals can show.
	Widget.SetSteps(0.0, 0.0);
	Widget.SetValue(0.123);
	TestTrue(TEXT("Without a step the last digit is it"), Widget.GetValue() == 0.12);
	Box.Press(EKeys::Right);
	TestTrue(TEXT("... for the keys too"), Widget.GetValue() == 0.13);

	// More than a float can count.
	Widget.SetValueFormat(INVTEXT("{Value} gold"), 0);
	Widget.SetSteps(1.0, 10.0);
	Box.SetFlag(TEXT("bHasMaxValue"), false);
	Widget.SetValue(16777217.0);
	Box.Press(EKeys::Right);
	TestEqual(TEXT("A purse past the reach of a float"), Widget.GetValueText().ToString(), FString(TEXT("16,777,218 gold")));
	Box.Listener->Take();
	Box.Press(EKeys::End);
	TestEqual(TEXT("Without a limit End goes nowhere"), Box.Listener->Take(), FString());
	Box.SetFlag(TEXT("bHasMinValue"), false);
	Widget.SetValue(0.0);
	Box.Press(EKeys::Left);
	TestEqual(TEXT("Without a lowest number it goes below zero"), Widget.GetValue(), -1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNumberBoxHoldTest, "PrismUI.NumberBox.Hold", PrismTests::Flags)

bool FPrismNumberBoxHoldTest::RunTest(const FString& Parameters)
{
	using namespace PrismNumberBoxTestsPrivate;
	FTestBox Box;
	UPrismNumberBox& Widget = *Box.Widget;
	SPrismNumberBox& Slate = Box.GetSlate();
	constexpr float Frame = 1.f / 60.f;
	const auto Hold = [&Slate](float Seconds)
	{
		for (float Time = 0.f; Time < Seconds; Time += Frame)
		{
			Slate.AdvanceHold(Frame);
		}
	};

	Widget.SetRange(1.0, 360.0);
	Widget.SetValue(12.0);
	Box.Down(EKeys::Right);
	Hold(0.3f);
	TestEqual(TEXT("Held for a moment it is still one step"), Widget.GetValue(), 13.0);
	Box.Down(EKeys::Right, /*bRepeat*/ true);
	TestEqual(TEXT("The keyboard's own repeat does not count"), Widget.GetValue(), 13.0);
	Hold(0.2f);
	TestTrue(TEXT("Held longer it goes on"), Widget.GetValue() > 13.0 && Widget.GetValue() < 17.0);
	Hold(1.5f);
	TestEqual(TEXT("... then in round numbers"), FMath::Fmod(Widget.GetValue(), 10.0), 0.0);
	TestTrue(TEXT("... and further"), Widget.GetValue() >= 50.0);
	Box.Up(EKeys::Left);
	TestTrue(TEXT("Another key let go is not the one held"), Slate.IsHolding());
	TestFalse(TEXT("Nothing is done while it is held"), Box.Listener->Take().Contains(TEXT("done")));
	Box.Up(EKeys::Right);
	const double LetGo = Widget.GetValue();
	TestEqual(TEXT("Let go it is done, once"), Box.Listener->Take(), TEXT("done ") + FString::SanitizeFloat(LetGo, 0));
	Hold(1.f);
	TestEqual(TEXT("... and stands still"), Widget.GetValue(), LetGo);

	Box.Down(EKeys::Right);
	Hold(10.f);
	TestEqual(TEXT("It stops at the limit"), Widget.GetValue(), 360.0);
	Box.Up(EKeys::Right);
	TestTrue(TEXT("... and is done there"), Box.Listener->Take().EndsWith(TEXT("360, done 360")));

	Widget.SetSteps(1.0, 0.0);
	Widget.SetValue(5.0);
	Box.Down(EKeys::Right);
	Hold(2.f);
	TestTrue(TEXT("Without a large step it keeps its pace"), Widget.GetValue() > 20.0 && Widget.GetValue() < 35.0);

	Widget.SetIsEnabled(false);
	const double Disabled = Widget.GetValue();
	Hold(1.f);
	TestEqual(TEXT("A box that is disabled lets go"), Widget.GetValue(), Disabled);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNumberBoxStickTest, "PrismUI.NumberBox.Stick", PrismTests::Flags)

bool FPrismNumberBoxStickTest::RunTest(const FString& Parameters)
{
	using namespace PrismNumberBoxTestsPrivate;
	FTestBox Box;
	UPrismNumberBox& Widget = *Box.Widget;
	SPrismNumberBox& Slate = Box.GetSlate();
	const auto MakeStick = [](float Value) { return FAnalogInputEvent(EKeys::Gamepad_LeftX, FModifierKeysState(), 0, false, 0, 0, Value); };
	const auto Push = [&Slate, &MakeStick](float Value) { Slate.OnAnalogValueChanged(FGeometry(), MakeStick(Value)); };

	Widget.SetValue(50.0);
	Push(0.f);
	Push(0.9f);
	Push(0.95f);
	TestEqual(TEXT("The stick pushed is a step"), Box.Listener->Take(), FString(TEXT("51")));
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Slate.AdvanceHold(0.1f);
	}
	TestTrue(TEXT("Held it goes on"), Widget.GetValue() > 51.0);
	Box.Listener->Take();
	Push(0.1f);
	TestTrue(TEXT("Let go it is done"), !Slate.IsHolding() && Box.Listener->Take().StartsWith(TEXT("done")));
	Widget.SetValue(50.0);
	Push(-0.9f);
	Push(0.9f);
	TestEqual(TEXT("Over to the other side is a step each"), Box.Listener->Take(), FString(TEXT("49, done 49, 50")));
	Push(0.f);

	// Pushed on the widget beside it, which is how the focus came here.
	Box.Listener->Take();
	FSlateApplication::Get().GetNavigationDirectionFromAnalog(MakeStick(0.9f));
	Push(0.9f);
	Push(0.95f);
	TestEqual(TEXT("A stick already pushed when the focus comes moves nothing"), Box.Listener->Take(), FString());
	Push(0.f);
	Push(0.9f);
	TestEqual(TEXT("... until it is let go"), Box.Listener->Take(), FString(TEXT("51")));
	Push(0.f);
	return true;
}

#endif
