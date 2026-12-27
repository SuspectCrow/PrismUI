#include "Blueprint/UserWidget.h"
#include "Core/PrismKeyCapture.h"
#include "Components/HorizontalBox.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Tests/PrismKeySelectorTestListener.h"
#include "Tests/PrismTestCommon.h"
#include "Widgets/PrismKeySelector.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismKeySelectorTestsPrivate
{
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

	FPrismKeyCaptureRules MakeRules(EPrismAcceptedKeys Accepted = EPrismAcceptedKeys::Any, bool bCombos = true)
	{
		FPrismKeyCaptureRules Rules;
		Rules.AcceptedKeys = Accepted;
		Rules.bAllowCombos = bCombos;
		Rules.CancelKeys = { EKeys::Escape, EKeys::Gamepad_Special_Left };
		return Rules;
	}

	bool SendKeyDown(const FKey& Key, bool bRepeat = false)
	{
		return FSlateApplication::Get().ProcessKeyDownEvent(FKeyEvent(Key, FModifierKeysState(), 0, bRepeat, 0, 0));
	}

	bool SendKeyUp(const FKey& Key)
	{
		return FSlateApplication::Get().ProcessKeyUpEvent(FKeyEvent(Key, FModifierKeysState(), 0, false, 0, 0));
	}

	FPointerEvent MakeMouseEvent(const FKey& Button, float WheelDelta = 0.f)
	{
		const TSet<FKey> NoButtons;
		return FPointerEvent(FSlateApplication::Get().CursorPointerIndex, FVector2D::ZeroVector, FVector2D::ZeroVector, NoButtons,
			Button, WheelDelta, FModifierKeysState());
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismKeyCaptureTest, "PrismUI.Input.KeyCapture", PrismTests::Flags)
bool FPrismKeyCaptureTest::RunTest(const FString& Parameters)
{
	using namespace PrismKeySelectorTestsPrivate;
	using R = EPrismKeyCaptureResult;

	FPrismKeyCapture Capture;
	Capture.Begin(MakeRules());
	TestTrue(TEXT("A key that was down before the capture is not taken on its release"), Capture.KeyUp(EKeys::Enter) == R::Ignored);
	TestTrue(TEXT("A repeat is not a press"), Capture.KeyDown(EKeys::H, /*bIsRepeat*/ true) == R::Ignored);
	TestTrue(TEXT("An axis is not a key"), Capture.KeyDown(EKeys::Gamepad_LeftX, false) == R::Ignored);
	TestTrue(TEXT("...nor the mouse's movement"), Capture.KeyDown(EKeys::MouseX, false) == R::Ignored);
	TestTrue(TEXT("Escape cancels"), Capture.KeyDown(EKeys::Escape, false) == R::Cancelled);
	TestTrue(TEXT("The pad's View button cancels"), Capture.KeyDown(EKeys::Gamepad_Special_Left, false) == R::Cancelled);
	TestTrue(TEXT("A key is chosen when it goes down"), Capture.KeyDown(EKeys::H, false) == R::Selected);
	TestTrue(TEXT("...alone"), Capture.GetChord() == FInputChord(EKeys::H));

	// Combos.
	Capture.Begin(MakeRules());
	TestTrue(TEXT("Ctrl waits for a key"), Capture.KeyDown(EKeys::LeftControl, false) == R::ModifiersChanged);
	TestTrue(TEXT("...and Shift too"), Capture.KeyDown(EKeys::RightShift, false) == R::ModifiersChanged);
	TestTrue(TEXT("The preview has both"), Capture.GetHeldModifiers().bCtrl && Capture.GetHeldModifiers().bShift && !Capture.GetHeldModifiers().Key.IsValid());
	TestTrue(TEXT("H makes the combo"), Capture.KeyDown(EKeys::H, false) == R::Selected);
	TestTrue(TEXT("Ctrl + Shift + H"), Capture.GetChord() == FInputChord(EKeys::H, EModifierKey::Control | EModifierKey::Shift));

	Capture.Begin(MakeRules());
	Capture.KeyDown(EKeys::LeftShift, false);
	TestTrue(TEXT("Shift pressed and released alone is chosen"), Capture.KeyUp(EKeys::LeftShift) == R::Selected);
	TestTrue(TEXT("...by itself"), Capture.GetChord() == FInputChord(EKeys::LeftShift));

	Capture.Begin(MakeRules());
	Capture.KeyDown(EKeys::LeftControl, false);
	Capture.KeyDown(EKeys::LeftAlt, false);
	TestTrue(TEXT("Alt released while Ctrl is held"), Capture.KeyUp(EKeys::LeftAlt) == R::Selected);
	TestTrue(TEXT("...is Alt with Ctrl"), Capture.GetChord() == FInputChord(EKeys::LeftAlt, EModifierKey::Control));

	Capture.Begin(MakeRules());
	Capture.KeyDown(EKeys::LeftControl, false);
	TestTrue(TEXT("The left mouse button takes the modifier too"), Capture.KeyDown(EKeys::LeftMouseButton, false) == R::Selected);
	TestTrue(TEXT("Ctrl + LMB"), Capture.GetChord() == FInputChord(EKeys::LeftMouseButton, EModifierKey::Control));

	Capture.Begin(MakeRules());
	Capture.KeyDown(EKeys::LeftControl, false);
	TestTrue(TEXT("A gamepad button with Ctrl held"), Capture.KeyDown(EKeys::Gamepad_FaceButton_Bottom, false) == R::Selected);
	TestTrue(TEXT("...takes no modifier"), Capture.GetChord() == FInputChord(EKeys::Gamepad_FaceButton_Bottom));

	Capture.Begin(MakeRules(EPrismAcceptedKeys::Any, /*bCombos*/ false));
	TestTrue(TEXT("Without combos Ctrl is chosen when it goes down"), Capture.KeyDown(EKeys::LeftControl, false) == R::Selected);

	// Devices and blocked keys.
	Capture.Begin(MakeRules(EPrismAcceptedKeys::KeyboardAndMouse));
	TestTrue(TEXT("Keyboard and mouse: no gamepad button"), Capture.KeyDown(EKeys::Gamepad_FaceButton_Bottom, false) == R::Ignored);
	TestTrue(TEXT("Keyboard and mouse: the wheel"), Capture.KeyDown(EKeys::MouseScrollUp, false) == R::Selected);

	Capture.Begin(MakeRules(EPrismAcceptedKeys::Gamepad));
	TestTrue(TEXT("Gamepad: no keyboard key"), Capture.KeyDown(EKeys::H, false) == R::Ignored);
	TestTrue(TEXT("Gamepad: no Ctrl either, not even as a modifier"), Capture.KeyDown(EKeys::LeftControl, false) == R::Ignored);
	TestTrue(TEXT("Gamepad: B can be bound"), Capture.KeyDown(EKeys::Gamepad_FaceButton_Right, false) == R::Selected);
	Capture.Begin(MakeRules(EPrismAcceptedKeys::Gamepad));
	TestTrue(TEXT("Gamepad: the trigger as a button"), Capture.KeyDown(EKeys::Gamepad_RightTrigger, false) == R::Selected);

	FPrismKeyCaptureRules Blocking = MakeRules();
	Blocking.BlockedKeys = { EKeys::Tab, EKeys::LeftControl };
	Capture.Begin(Blocking);
	TestTrue(TEXT("A blocked key is not chosen"), Capture.KeyDown(EKeys::Tab, false) == R::Ignored);
	TestTrue(TEXT("A blocked modifier still waits for a key"), Capture.KeyDown(EKeys::LeftControl, false) == R::ModifiersChanged);
	TestTrue(TEXT("...but released alone is not chosen"), Capture.KeyUp(EKeys::LeftControl) == R::ModifiersChanged);
	Capture.KeyDown(EKeys::LeftControl, false);
	TestTrue(TEXT("...and makes a combo"), Capture.KeyDown(EKeys::K, false) == R::Selected);
	TestTrue(TEXT("Ctrl + K"), Capture.GetChord() == FInputChord(EKeys::K, EModifierKey::Control));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismKeySelectorTest, "PrismUI.Widgets.KeySelector", PrismTests::Flags)
bool FPrismKeySelectorTest::RunTest(const FString& Parameters)
{
	using namespace PrismKeySelectorTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the selector in"), World) || !TestTrue(TEXT("Slate runs"), FSlateApplication::IsInitialized()))
	{
		return false;
	}
	UPrismKeySelector* Selector = CreateWidget<UPrismKeySelector>(World, UPrismKeySelector::StaticClass());
	Selector->TakeWidget();
	if (!TestTrue(TEXT("The ready layout has a background, a chip, a time strip and a text"),
		Selector->GetBackground() && Selector->GetChip() && Selector->GetTimeoutFill() && Selector->GetKeyTextWidget()))
	{
		return false;
	}
	UPrismKeySelectorTestListener* Listener = NewObject<UPrismKeySelectorTestListener>();
	Selector->OnKeySelected.AddDynamic(Listener, &UPrismKeySelectorTestListener::HandleSelected);
	Selector->OnCancelled.AddDynamic(Listener, &UPrismKeySelectorTestListener::HandleCancelled);
	Selector->OnListeningChanged.AddDynamic(Listener, &UPrismKeySelectorTestListener::HandleListeningChanged);

	TestEqual(TEXT("No key: the empty text"), Selector->GetKeyTextWidget()->GetText().ToString(), FString(TEXT("Unbound")));
	Selector->SetSelectedKey(FInputChord(EKeys::H, EModifierKey::Control));
	TestEqual(TEXT("A combo is shown with its modifiers"), Selector->GetKeyTextWidget()->GetText().ToString(), FString(TEXT("Ctrl + H")));
	TestEqual(TEXT("Set Selected Key reports nothing"), Listener->SelectedCount, 0);

	// A combo pressed through Slate, as a player would.
	Selector->StartListening();
	TestTrue(TEXT("It waits"), Selector->IsListening());
	TestEqual(TEXT("...with the waiting text"), Selector->GetKeyText().ToString(), FString(TEXT("Press a key")));
	TestEqual(TEXT("...and the whole time left"), Selector->GetTimeLeftFraction(), 1.f);
	TestEqual(TEXT("...shown by the strip"), Selector->GetTimeoutFill()->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestTrue(TEXT("Ctrl is used up"), SendKeyDown(EKeys::LeftControl));
	TestEqual(TEXT("The combo shows as it grows"), Selector->GetKeyText().ToString(), FString(TEXT("Ctrl + ...")));
	TestTrue(TEXT("J is used up"), SendKeyDown(EKeys::J));
	SendKeyUp(EKeys::J);
	SendKeyUp(EKeys::LeftControl);
	TestFalse(TEXT("A key ends the wait"), Selector->IsListening());
	TestEqual(TEXT("It is reported once"), Listener->SelectedCount, 1);
	TestTrue(TEXT("...as Ctrl + J"), Listener->LastChord == FInputChord(EKeys::J, EModifierKey::Control));
	TestEqual(TEXT("...and shown"), Selector->GetKeyTextWidget()->GetText().ToString(), FString(TEXT("Ctrl + J")));
	TestEqual(TEXT("The strip is gone"), Selector->GetTimeoutFill()->GetVisibility(), ESlateVisibility::Collapsed);
	TestTrue(TEXT("Waiting started and stopped"), Listener->ListeningChanges == TArray<bool>({ true, false }));
	TestFalse(TEXT("After the wait, keys are not taken"), Selector->HandleCapturedKeyDown(EKeys::K, false));

	// A chip per key.
	FPrismKeySelectorLook PerKey;
	PerKey.bChipPerKey = true;
	Selector->SetLook(PerKey);
	const auto CountChips = [Selector]()
	{
		int32 Count = 0;
		for (const UWidget* Child : Selector->GetModifiers()->GetAllChildren())
		{
			Count += Child->IsA<UPanelWidget>() ? 1 : 0;
		}
		return Count;
	};
	const auto MainChip = [Selector]() { return Selector->GetKeyTextWidget()->GetText().ToString(); };
	TestTrue(TEXT("Chip Per Key: Ctrl has its own chip, J the main one"), CountChips() == 1 && MainChip() == TEXT("J"));
	TestEqual(TEXT("...and code still reads the whole combo"), Selector->GetKeyText().ToString(), FString(TEXT("Ctrl + J")));
	Selector->StartListening();
	TestTrue(TEXT("Waiting: one chip with the waiting text"), CountChips() == 0 && MainChip() == TEXT("Press a key"));
	SendKeyDown(EKeys::LeftControl);
	SendKeyDown(EKeys::LeftAlt);
	TestTrue(TEXT("The combo grows chip by chip"), CountChips() == 2 && MainChip() == TEXT("..."));
	SendKeyDown(EKeys::J);
	SendKeyUp(EKeys::J);
	SendKeyUp(EKeys::LeftAlt);
	SendKeyUp(EKeys::LeftControl);
	TestTrue(TEXT("...and ends with the key on the main chip"), CountChips() == 2 && MainChip() == TEXT("J"));
	Selector->SetLook(FPrismKeySelectorLook());
	TestTrue(TEXT("Off: one chip again"), CountChips() == 0 && MainChip() == TEXT("Ctrl + Alt + J"));

	// The mouse wheel and a mouse button, wherever the cursor is.
	Selector->StartListening();
	TestTrue(TEXT("The wheel is used up"), FSlateApplication::Get().ProcessMouseWheelOrGestureEvent(MakeMouseEvent(FKey(), 1.f), nullptr));
	TestTrue(TEXT("Wheel up is chosen"), Selector->GetSelectedKey() == FInputChord(EKeys::MouseScrollUp));
	Selector->StartListening();
	TestTrue(TEXT("A mouse button is used up"), Selector->HandleCapturedKeyDown(EKeys::ThumbMouseButton, false));
	TestTrue(TEXT("...and chosen"), Selector->GetSelectedKey() == FInputChord(EKeys::ThumbMouseButton));
	TestEqual(TEXT("...under its short name"), Selector->GetKeyText().ToString(), FString(TEXT("M4")));

	// Refused keys, cancel keys and the release of the key that started the wait.
	Selector->SetAcceptedKeys(EPrismAcceptedKeys::Gamepad);
	Selector->StartListening();
	TestFalse(TEXT("The release of a key held before the wait goes on"), Selector->HandleCapturedKeyUp(EKeys::Enter));
	TestTrue(TEXT("A refused key is used up too"), SendKeyDown(EKeys::H));
	TestTrue(TEXT("...without ending the wait"), Selector->IsListening());
	const int32 SelectedBefore = Listener->SelectedCount;
	TestTrue(TEXT("Escape is used up"), SendKeyDown(EKeys::Escape));
	SendKeyUp(EKeys::Escape);
	TestFalse(TEXT("Escape ends the wait"), Selector->IsListening());
	TestEqual(TEXT("...as a cancel"), Listener->CancelledCount, 1);
	TestEqual(TEXT("...with no key reported"), Listener->SelectedCount, SelectedBefore);
	TestTrue(TEXT("...and the old key kept"), Selector->GetSelectedKey() == FInputChord(EKeys::ThumbMouseButton));
	Selector->SetAcceptedKeys(EPrismAcceptedKeys::Any);

	// Running out of time.
	Selector->StartListening();
	Selector->TickListening(4.f);
	TestTrue(TEXT("The strip empties with time"), FMath::IsNearlyEqual(Selector->GetTimeLeftFraction(), 0.6f, 0.01f));
	Selector->TickListening(7.f);
	TestFalse(TEXT("The time runs out"), Selector->IsListening());
	TestEqual(TEXT("...as a cancel"), Listener->CancelledCount, 2);

	// One selector at a time.
	UPrismKeySelector* Other = CreateWidget<UPrismKeySelector>(World, UPrismKeySelector::StaticClass());
	Other->TakeWidget();
	Selector->StartListening();
	Other->StartListening();
	TestFalse(TEXT("Starting another selector stops the first"), Selector->IsListening());
	TestEqual(TEXT("...as a cancel"), Listener->CancelledCount, 3);
	TestTrue(TEXT("The other one waits"), Other->IsListening());
	Other->CancelListening();

	Selector->SetIsEnabled(false);
	Selector->StartListening();
	TestFalse(TEXT("A disabled selector does not wait"), Selector->IsListening());
	return true;
}

#endif
