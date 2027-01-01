// Prism Number Boxes in a running game with a window: used with the keyboard, a gamepad's keys and the mouse.

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBox.h"
#include "Misc/AutomationTest.h"
#include "Slate/SPrismNumberBox.h"
#include "Slate/SPrismNumberButton.h"
#include "Tests/PrismCarouselTestTypes.h"
#include "Tests/PrismNumberBoxTestListener.h"
#include "Tests/PrismScreenGame.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/Input/SEditableText.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismNumberBox.h"
#include "Widgets/Text/STextBlock.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismNumberBoxScreenTestsPrivate
{
	using PrismTests::FScreenGame;

	constexpr int32 MaxFramesToWait = 200;
	constexpr float FrameSeconds = 0.01f;

	/** Two number boxes, one under the other, each with a button on both sides. */
	struct FScreen
	{
		explicit FScreen(FScreenGame& InGame)
			: Game(InGame)
			, Widget(CreateWidget<UPrismCarouselTestScreen>(InGame.Controller, UPrismCarouselTestScreen::StaticClass()))
			, Listener(NewObject<UPrismNumberBoxTestListener>())
		{
			UWidgetTree& Tree = *Widget->WidgetTree;
			UVerticalBox* Column = Tree.ConstructWidget<UVerticalBox>();
			Tree.RootWidget = Column;
			for (UPrismNumberBox** Each : { &Upper, &Lower })
			{
				UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
				Column->AddChild(Row);
				UPrismButton* Button = Tree.ConstructWidget<UPrismButton>();
				Row->AddChild(Button);
				Before = Before ? Before : Button;
				*Each = Tree.ConstructWidget<UPrismNumberBox>();
				Row->AddChild(*Each);
				Row->AddChild(Tree.ConstructWidget<UPrismButton>());
			}
			Upper->OnValueChanged.AddDynamic(Listener.Get(), &UPrismNumberBoxTestListener::HandleChanged);
			Upper->OnValueCommitted.AddDynamic(Listener.Get(), &UPrismNumberBoxTestListener::HandleCommitted);
			Upper->SetRange(1.0, 360.0);
			Upper->SetValue(12.0);
			Widget->AddToViewport();
			Widget->ActivateWidget();
			for (int32 Frame = 0; Frame < MaxFramesToWait && Upper->GetCachedGeometry().GetLocalSize().IsNearlyZero(); ++Frame)
			{
				Game.Tick();
			}
			Upper->SetFocus();
			Game.Tick(2);
		}

		~FScreen() { Widget->RemoveFromParent(); }

		SPrismNumberBox& GetSlate() const { return *Upper->GetSlateNumberBox(); }

		static FVector2D GetCenter(const SWidget& Each)
		{
			return FVector2D(Each.GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
		}

		/** What the operating system sends for a typed character: the key, the character, and the key let go. */
		void Type(const FString& Text) const
		{
			for (const TCHAR Character : Text)
			{
				Game.App.ProcessKeyCharEvent(FCharacterEvent(Character, FModifierKeysState(), 0, false));
				Game.Tick();
			}
		}

		void Wait(float Seconds) const
		{
			const double End = FPlatformTime::Seconds() + Seconds;
			while (FPlatformTime::Seconds() < End)
			{
				FPlatformProcess::Sleep(FrameSeconds);
				Game.Tick();
			}
		}

		/** "upper", "lower", "typing" or "elsewhere". */
		FString GetFocus() const
		{
			const TSharedPtr<SWidget> Focused = Game.GetFocused();
			return Focused.Get() == &GetSlate() ? TEXT("upper")
				: Focused == GetSlate().GetEditor() ? TEXT("typing")
				: Focused == Lower->GetSlateNumberBox() ? TEXT("lower") : TEXT("elsewhere");
		}

		FString GetShown() const { return GetSlate().GetLabel()->GetText().ToString(); }

		FScreenGame& Game;
		TStrongObjectPtr<UPrismCarouselTestScreen> Widget;
		TStrongObjectPtr<UPrismNumberBoxTestListener> Listener;
		UPrismButton* Before = nullptr;
		UPrismNumberBox* Upper = nullptr;
		UPrismNumberBox* Lower = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNumberBoxKeysTest, "PrismUI.NumberBox.KeysOnScreen", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismNumberBoxKeysTest::RunTest(const FString& Parameters)
{
	using namespace PrismNumberBoxScreenTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);

	struct FDevice
	{
		const TCHAR* Name;
		FKey Left;
		FKey Right;
		FKey Up;
		FKey Down;
	};
	const FDevice Devices[] = {
		{ TEXT("keyboard"), EKeys::Left, EKeys::Right, EKeys::Up, EKeys::Down },
		{ TEXT("gamepad"), EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down },
	};
	for (const FDevice& Device : Devices)
	{
		const auto Named = [&Device](const TCHAR* What) { return FString::Printf(TEXT("%s: %s"), Device.Name, What); };
		TestEqual(*Named(TEXT("it starts on the upper box")), Screen.GetFocus(), FString(TEXT("upper")));
		Game.Press(Device.Right);
		Game.Press(Device.Right);
		Game.Press(Device.Left);
		TestEqual(*Named(TEXT("left and right move the number")), Screen.Listener->Take(), FString(TEXT("13, done 13, 14, done 14, 13, done 13")));
		TestEqual(*Named(TEXT("... and not the focus, with a button on each side")), Screen.GetFocus(), FString(TEXT("upper")));
		Game.Press(Device.Down);
		TestEqual(*Named(TEXT("down leaves the box")), Screen.GetFocus(), FString(TEXT("lower")));
		Game.Press(Device.Right);
		TestEqual(*Named(TEXT("... for the next one")), Screen.Lower->GetValue(), 1.0);
		Game.Press(Device.Up);
		TestEqual(*Named(TEXT("up comes back")), Screen.GetFocus(), FString(TEXT("upper")));

		// Held for real: the box's own clock has to run, and to stop.
		Game.App.ProcessKeyDownEvent(FKeyEvent(Device.Right, FModifierKeysState(), 0, false, 0, 0));
		Screen.Wait(0.8f);
		const double Held = Screen.Upper->GetValue();
		TestTrue(*Named(TEXT("held it goes on")), Held >= 16.0);
		Game.App.ProcessKeyUpEvent(FKeyEvent(Device.Right, FModifierKeysState(), 0, false, 0, 0));
		Screen.Wait(0.3f);
		TestEqual(*Named(TEXT("let go it stands still")), Screen.Upper->GetValue(), Held);
		TestTrue(*Named(TEXT("... and is done once")), Screen.Listener->Take().EndsWith(TEXT(", done ") + FString::SanitizeFloat(Held, 0)));

		// The focus leaves while the key is still down.
		Game.App.ProcessKeyDownEvent(FKeyEvent(Device.Right, FModifierKeysState(), 0, false, 0, 0));
		Screen.Lower->SetFocus();
		TestFalse(*Named(TEXT("a box that loses the focus lets go")), Screen.GetSlate().IsHolding());
		Game.App.ProcessKeyUpEvent(FKeyEvent(Device.Right, FModifierKeysState(), 0, false, 0, 0));
		Screen.Upper->SetFocus();
		Screen.Upper->SetValue(12.0);
		Screen.Lower->SetValue(0.0);
		Screen.Listener->Take();
		Game.Tick(2);
	}

	// CommonUI turns accept into a click where the cursor is, which a game moves to what has the focus.
	Game.PointAt(FScreen::GetCenter(Screen.GetSlate()));
	Game.Press(EKeys::Gamepad_FaceButton_Bottom);
	TestFalse(TEXT("gamepad: accept opens no typing, which it could not do"), Screen.GetSlate().IsEditing());
	TestEqual(TEXT("gamepad: ... and changes nothing"), Screen.Listener->Take(), FString());

	// Typing with the keyboard.
	Screen.Type(TEXT("45"));
	TestEqual(TEXT("A digit starts typing"), Screen.GetFocus(), FString(TEXT("typing")));
	TestEqual(TEXT("... and is the first one"), Screen.GetSlate().GetEditor()->GetText().ToString(), FString(TEXT("45")));
	Screen.Type(TEXT("a.x"));
	TestEqual(TEXT("Nothing but a whole number can be typed"), Screen.GetSlate().GetEditor()->GetText().ToString(), FString(TEXT("45")));
	TestEqual(TEXT("The number waits for the end of it"), Screen.Upper->GetValue(), 12.0);
	Game.Press(EKeys::Enter);
	TestEqual(TEXT("Enter keeps it"), Screen.Listener->Take(), FString(TEXT("45, done 45")));
	TestEqual(TEXT("... and the focus is the box's again"), Screen.GetFocus(), FString(TEXT("upper")));
	TestFalse(TEXT("... not typing any more"), Screen.GetSlate().IsEditing());

	Game.Press(EKeys::Enter);
	TestEqual(TEXT("Enter starts from the number"), Screen.GetSlate().GetEditor()->GetText().ToString(), FString(TEXT("45")));
	Screen.Type(TEXT("999"));
	TestEqual(TEXT("... all of it selected, so typing replaces it"), Screen.GetSlate().GetEditor()->GetText().ToString(), FString(TEXT("999")));
	Game.Press(EKeys::Enter);
	TestEqual(TEXT("A number outside the limits becomes the nearest"), Screen.GetShown(), FString(TEXT("360")));
	Screen.Listener->Take();

	Screen.Type(TEXT("7"));
	Game.Press(EKeys::Escape);
	TestEqual(TEXT("Escape drops what was typed"), Screen.Upper->GetValue(), 360.0);
	TestEqual(TEXT("... without a word"), Screen.Listener->Take(), FString());
	TestEqual(TEXT("... and stays in the box"), Screen.GetFocus(), FString(TEXT("upper")));
	TestTrue(TEXT("... and on the screen"), Screen.Widget->IsActivated());

	Screen.Type(TEXT("8"));
	Game.Press(EKeys::Right);
	Game.Press(EKeys::Left);
	Game.Press(EKeys::Left);
	TestEqual(TEXT("Left and right stay in the text while typing"), Screen.GetFocus(), FString(TEXT("typing")));
	Game.Press(EKeys::Down);
	TestEqual(TEXT("Down leaves it"), Screen.GetFocus(), FString(TEXT("lower")));
	TestEqual(TEXT("... and keeps what was typed"), Screen.Listener->Take(), FString(TEXT("8, done 8")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismNumberBoxMouseTest, "PrismUI.NumberBox.MouseOnScreen", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)

bool FPrismNumberBoxMouseTest::RunTest(const FString& Parameters)
{
	using namespace PrismNumberBoxScreenTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	const FVector2D Minus = FScreen::GetCenter(*Screen.GetSlate().GetButton(false));
	const FVector2D Plus = FScreen::GetCenter(*Screen.GetSlate().GetButton(true));
	const FVector2D Number = FScreen::GetCenter(Screen.GetSlate());

	Screen.Before->SetFocus();
	Game.Click(Plus, EKeys::LeftMouseButton);
	Game.Click(Plus, EKeys::LeftMouseButton);
	Game.Click(Minus, EKeys::LeftMouseButton);
	TestEqual(TEXT("A click is a step"), Screen.Listener->Take(), FString(TEXT("13, done 13, 14, done 14, 13, done 13")));
	TestEqual(TEXT("The focus is the box's"), Screen.GetFocus(), FString(TEXT("upper")));
	TestFalse(TEXT("... without a ring, for the mouse"), EnumHasAnyFlags(Screen.Upper->GetStateFlags(), EPrismWidgetState::Focused));

	const FVector2D ButtonBefore = Plus;
	Game.PointAt(Plus);
	Game.App.ProcessMouseButtonDownEvent(nullptr, Game.MakePointer(Plus, EKeys::LeftMouseButton, true));
	Screen.Wait(2.f);
	const double Held = Screen.Upper->GetValue();
	TestTrue(TEXT("Held it goes on in round numbers"), Held >= 30.0 && FMath::Fmod(Held, 10.0) == 0.0);
	TestTrue(TEXT("The button stays under the pointer"), FScreen::GetCenter(*Screen.GetSlate().GetButton(true)).Equals(ButtonBefore, 0.5));
	Game.App.ProcessMouseButtonUpEvent(Game.MakePointer(Plus, EKeys::LeftMouseButton, false));
	Screen.Wait(0.3f);
	TestEqual(TEXT("Let go it stands still"), Screen.Upper->GetValue(), Held);

	// Held to the end of the range, where the button fades: it must still hear that it was let go.
	Screen.Upper->SetValue(359.0);
	Game.App.ProcessMouseButtonDownEvent(nullptr, Game.MakePointer(Plus, EKeys::LeftMouseButton, true));
	Screen.Wait(0.6f);
	TestTrue(TEXT("At the limit the plus fades"), Screen.GetSlate().GetButton(true)->IsAtLimit());
	Game.App.ProcessMouseButtonUpEvent(Game.MakePointer(Plus, EKeys::LeftMouseButton, false));
	TestFalse(TEXT("... and lets go"), Screen.GetSlate().IsHolding());
	TestTrue(TEXT("... done at the limit"), Screen.Listener->Take().EndsWith(TEXT("360, done 360")));

	Game.Click(Number, EKeys::LeftMouseButton);
	TestEqual(TEXT("A click on the number starts typing"), Screen.GetFocus(), FString(TEXT("typing")));
	TestTrue(TEXT("... and lights the frame"), EnumHasAnyFlags(Screen.Upper->GetStateFlags(), EPrismWidgetState::Focused));
	Screen.Type(TEXT("20"));
	TestEqual(TEXT("... over the number"), Screen.GetSlate().GetEditor()->GetText().ToString(), FString(TEXT("20")));
	Game.Click(Plus, EKeys::LeftMouseButton);
	TestEqual(TEXT("A button pressed while typing goes on from what was typed"), Screen.Listener->Take(), FString(TEXT("20, done 20, 21, done 21")));
	TestFalse(TEXT("... and typing is over"), Screen.GetSlate().IsEditing());

	Game.Click(Number, EKeys::LeftMouseButton);
	Screen.Type(TEXT("30"));
	Game.Click(FScreen::GetCenter(*Screen.Before->GetCachedWidget()), EKeys::LeftMouseButton);
	TestEqual(TEXT("A click elsewhere keeps what was typed"), Screen.Listener->Take(), FString(TEXT("30, done 30")));

	Screen.Upper->SetIsEnabled(false);
	Game.Click(Plus, EKeys::LeftMouseButton);
	Game.Click(Number, EKeys::LeftMouseButton);
	TestEqual(TEXT("A disabled box does nothing"), Screen.Listener->Take(), FString());
	TestFalse(TEXT("... nor does it start typing"), Screen.GetSlate().IsEditing());
	return true;
}

#endif
