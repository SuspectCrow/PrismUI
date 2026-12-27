#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Core/PrismTheme.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Slate/SPrismLoadingFill.h"
#include "Styles/PrismStyleAsset.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestHoldButton.h"
#include "Widgets/PrismLoadingFill.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismButtonHoldTestsPrivate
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

	/** A held button on its own, with what a test presses and counts. */
	struct FHeldButton
	{
		UPrismTestHoldButton* Button = nullptr;
		UButton* Root = nullptr;
		UPrismLoadingFill* Fill = nullptr;
		TSharedPtr<SWidget> Slate;
		int32 Clicks = 0;

		bool Create()
		{
			UWorld* World = FindAnyWorld();
			Button = World ? CreateWidget<UPrismTestHoldButton>(World, UPrismTestHoldButton::StaticClass()) : nullptr;
			Root = Button ? Cast<UButton>(Button->WidgetTree->RootWidget) : nullptr;
			Fill = Button ? Button->GetLoadingFill() : nullptr;
			if (!Root || !Fill)
			{
				return false;
			}
			Button->SetRequiresHold(true);
			Button->OnClicked().AddLambda([this]() { ++Clicks; });
			Slate = Button->TakeWidget();
			return true;
		}
		~FHeldButton()
		{
			Slate.Reset();
			if (Button)
			{
				Button->Close();
				Button->ReleaseSlateResources(true);
			}
		}
		void Press() const { Root->OnPressed.Broadcast(); }
		/** As Slate does it: the release first, then the click. */
		void Release() const
		{
			Root->OnReleased.Broadcast();
			Root->OnClicked.Broadcast();
		}
		/** Holds for this long at 20 frames a second. False when the hold ended before. */
		bool HoldFor(float Seconds) const
		{
			for (int32 Frame = 0; Frame < FMath::RoundToInt32(Seconds / 0.05f); ++Frame)
			{
				if (!Button->Hold(0.05f))
				{
					return false;
				}
			}
			return true;
		}
		float SlateProgress() const { return Fill->GetSlateFill().IsValid() ? Fill->GetSlateFill()->GetProgress() : -1.f; }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonHoldTest, "PrismUI.Widgets.ButtonHold", PrismTests::Flags)
bool FPrismButtonHoldTest::RunTest(const FString& Parameters)
{
	PrismButtonHoldTestsPrivate::FHeldButton Held;
	if (!TestTrue(TEXT("The button and its fill exist"), Held.Create()))
	{
		return false;
	}
	UPrismTestHoldButton* Button = Held.Button;

	TestEqual(TEXT("Requires Hold with nothing else set: the theme's second"), Button->GetRequiredHoldTime(), 1.f, 0.0001f);
	TestFalse(TEXT("At rest the fill is hidden"), Held.Fill->IsVisible());

	// Let go early: no click, and the fill goes back instead of jumping.
	Held.Press();
	TestTrue(TEXT("Half a second is not enough"), Held.HoldFor(0.5f));
	TestTrue(TEXT("The fill shows the half"), Held.Fill->IsVisible() && FMath::IsNearlyEqual(Held.SlateProgress(), 0.5f, 0.001f));
	Held.Release();
	TestEqual(TEXT("Let go early: no click"), Held.Clicks, 0);
	TestTrue(TEXT("...and the fill has not jumped"), FMath::IsNearlyEqual(Held.SlateProgress(), 0.5f, 0.001f));
	Button->AdvanceHoldRewind(0.06f);
	TestEqual(TEXT("It goes back, a full one in 0.3 s"), Held.SlateProgress(), 0.3f, 0.001f);

	// Pressed again on the way back: the hold starts over, and the fill meets it.
	Held.Press();
	Held.HoldFor(0.1f);
	TestEqual(TEXT("Held again: the fill does not drop to the new hold at once"), Held.SlateProgress(), 0.3f, 0.001f);
	Button->AdvanceHoldRewind(1.f);
	TestEqual(TEXT("...it goes back only as far as the new hold"), Held.SlateProgress(), 0.1f, 0.001f);
	Held.Release();
	Button->AdvanceHoldRewind(1.f);
	TestFalse(TEXT("All the way back: hidden"), Held.Fill->IsVisible());

	// Held to the end: one click, while the button is still down.
	Held.Press();
	TestFalse(TEXT("Held to the end"), Held.HoldFor(1.1f));
	TestEqual(TEXT("...one click"), Held.Clicks, 1);
	TestTrue(TEXT("...and the fill is gone at once"), !Held.Fill->IsVisible() && Button->GetShownHold() == 0.f);
	Held.Release();
	TestEqual(TEXT("Letting go does not click again"), Held.Clicks, 1);

	// A frame longer than the hold must not finish it.
	Held.Press();
	TestTrue(TEXT("A hitch of two seconds is not a hold"), Button->Hold(2.f));
	TestTrue(TEXT("...it counts as one short frame"), Held.SlateProgress() < 0.2f);
	Held.Release();
	Button->AdvanceHoldRewind(1.f);

	// The button stops being clickable while it is held.
	Held.Press();
	Held.HoldFor(0.5f);
	Button->SetIsEnabled(false);
	TestFalse(TEXT("Disabled while held: the hold ends"), Button->Hold(0.05f));
	Button->AdvanceHoldRewind(1.f);
	TestFalse(TEXT("...and the fill goes back"), Held.Fill->IsVisible());
	Button->SetIsEnabled(true);
	Held.Release();
	Held.Press();
	Held.HoldFor(0.5f);
	Button->SetIsLoading(true);
	TestFalse(TEXT("Loading while held: the hold ends too"), Button->Hold(0.05f));
	Button->SetIsLoading(false);
	Held.Release();
	Button->AdvanceHoldRewind(1.f);
	TestEqual(TEXT("Neither clicked"), Held.Clicks, 1);

	// The pointer leaves the button: a key's hold goes on, a mouse button's ends, as a click let go beside it does.
	Held.Press();
	Held.HoldFor(0.5f);
	Button->LosePointer();
	Button->AdvanceHoldRewind(1.f);
	TestEqual(TEXT("A key's hold goes on without the pointer"), Held.SlateProgress(), 0.5f, 0.001f);
	const FVector2f OffScreen(-100000.f, -100000.f);
	const FPointerEvent Down(0u, FSlateApplication::CursorPointerIndex, OffScreen, OffScreen, { EKeys::LeftMouseButton }, EKeys::LeftMouseButton, 0.f, FModifierKeysState());
	FSlateApplication::Get().ProcessMouseButtonDownEvent(nullptr, Down);
	Button->LosePointer();
	FSlateApplication::Get().ProcessMouseButtonUpEvent(FPointerEvent(0u, FSlateApplication::CursorPointerIndex, OffScreen, OffScreen, {}, EKeys::LeftMouseButton, 0.f, FModifierKeysState()));
	Button->AdvanceHoldRewind(1.f);
	TestFalse(TEXT("A mouse button's hold ends when the pointer leaves"), Held.Fill->IsVisible());
	Held.Release();
	TestEqual(TEXT("...without a click"), Held.Clicks, 1);

	// The screen closes with the key still down, then opens again.
	Held.Press();
	Held.HoldFor(0.5f);
	Button->Close();
	TestTrue(TEXT("Closed while held: no fill left"), Button->GetShownHold() == 0.f && !Held.Fill->IsVisible());
	Button->Reopen();
	TestFalse(TEXT("...and not pressed when it opens again"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Pressed));

	// A key that is still down from the screen before only repeats.
	const FKeyEvent Repeat(EKeys::Enter, FModifierKeysState(), 0, /*bInIsRepeat*/ true, 0, 0);
	const FKeyEvent Fresh(EKeys::Enter, FModifierKeysState(), 0, /*bInIsRepeat*/ false, 0, 0);
	const FKeyEvent OtherRepeat(EKeys::Down, FModifierKeysState(), 0, /*bInIsRepeat*/ true, 0, 0);
	TestTrue(TEXT("A repeat of Enter does not press the button"), Button->PreviewKeyDown(Repeat).IsEventHandled());
	TestFalse(TEXT("Enter itself does"), Button->PreviewKeyDown(Fresh).IsEventHandled());
	TestFalse(TEXT("A held arrow key still moves"), Button->PreviewKeyDown(OtherRepeat).IsEventHandled());
	Held.Press();
	TestFalse(TEXT("The repeats of a press of its own pass"), Button->PreviewKeyDown(Repeat).IsEventHandled());
	Held.Release();

	// Without Requires Hold nothing changes.
	Button->SetRequiresHold(false);
	Held.Press();
	Held.Release();
	TestEqual(TEXT("Requires Hold off: a click is a click"), Held.Clicks, 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonHoldSettingsTest, "PrismUI.Widgets.ButtonHoldSettings", PrismTests::Flags)
bool FPrismButtonHoldSettingsTest::RunTest(const FString& Parameters)
{
	PrismButtonHoldTestsPrivate::FHeldButton Held;
	if (!TestTrue(TEXT("The button and its fill exist"), Held.Create()))
	{
		return false;
	}
	UPrismTestHoldButton* Button = Held.Button;

	// The time: the theme's, or a Hold Data class's.
	const FName Token(TEXT("Duration.Hold"));
	UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
	Theme->Numbers.Add(Token, 0.5f);
	Button->SetThemeOverride(Theme);
	Button->HandleThemeChanged();
	TestEqual(TEXT("The theme's Duration.Hold"), Button->GetRequiredHoldTime(), 0.5f, 0.0001f);
	Theme->Numbers.Remove(Token);
	Button->HandleThemeChanged();
	TestEqual(TEXT("A theme without the token: a second"), Button->GetRequiredHoldTime(), 1.f, 0.0001f);
	Theme->Numbers.Add(Token, 0.f);
	Button->HandleThemeChanged();
	Held.Press();
	Button->Hold(0.02f);
	Held.Release();
	TestEqual(TEXT("A Duration.Hold of 0 clicks on the first frame"), Held.Clicks, 1);
	Button->SetHoldData(UPrismTestHoldData::StaticClass());
	TestEqual(TEXT("A Hold Data class wins over the theme"), Button->GetRequiredHoldTime(), 0.4f, 0.0001f);
	Button->SetHoldData(nullptr);
	Button->SetThemeOverride(nullptr);
	Button->HandleThemeChanged();
	TestEqual(TEXT("Without either it is the theme's again"), Button->GetRequiredHoldTime(), 1.f, 0.0001f);

	// The look: the label's colour, or the style's.
	const TSharedPtr<SPrismLoadingFill> Slate = Held.Fill->GetSlateFill();
	Held.Press();
	Held.HoldFor(0.5f);
	TestTrue(TEXT("Without a style: the content colour at a quarter"), !Slate->GetColor().IsSet() && FMath::IsNearlyEqual(Slate->GetOpacity(), 0.25f));
	UPrismButtonStyle* Style = NewObject<UPrismButtonStyle>(GetTransientPackage());
	Style->bHoldFillUsesContentColor = false;
	Style->HoldFillColor = FPrismColor(FLinearColor::Red);
	Style->HoldFillOpacity = 0.6f;
	Button->SetPrismStyle(Style);
	TestTrue(TEXT("A style's own colour and opacity, on a fill that already shows"), Slate->GetColor().IsSet()
		&& PrismTests::NearlyEqual(*Slate->GetColor(), FLinearColor::Red) && FMath::IsNearlyEqual(Slate->GetOpacity(), 0.6f));
	Held.Release();

	// Busy Mode Fill shares the fill and comes first, in its own look.
	Button->SetBusyMode(EPrismButtonBusyMode::Fill);
	Button->SetIsLoading(true);
	Button->SetLoadingProgress(0.8f);
	Button->AdvanceLoadingTime(0.2f);
	TestTrue(TEXT("Loading takes the fill over from a hold on its way back"), Button->GetShownHold() > 0.f && Held.Fill->IsVisible()
		&& FMath::IsNearlyEqual(Held.SlateProgress(), 0.8f, 0.001f));
	TestTrue(TEXT("...in the content colour"), !Slate->GetColor().IsSet() && FMath::IsNearlyEqual(Slate->GetOpacity(), 0.25f));
	Button->AdvanceHoldRewind(1.f);
	Button->SetIsLoading(false);
	Button->AdvanceLoadingTime(0.5f);
	TestFalse(TEXT("Both over: hidden"), Held.Fill->IsVisible());

	// An input action's key fills the button at the button's own speed. The time of the action's Hold trigger ends
	// earlier here (1 is told, and the action runs), which changes nothing.
	const auto HoldActionFor = [Button](float Seconds)
	{
		for (int32 Frame = 0; Frame < FMath::RoundToInt32(Seconds / 0.05f); ++Frame)
		{
			Button->HoldAction(0.05f);
		}
	};
	Held.Clicks = 0;
	Button->TellActionPressed();
	HoldActionFor(0.6f);
	TestEqual(TEXT("An input action's key fills the button as the mouse does"), Held.SlateProgress(), 0.6f, 0.001f);
	Button->TellActionProgress(1.f);
	Button->TriggerAction();
	TestEqual(TEXT("The end of the action's own time does not click"), Held.Clicks, 0);
	TestTrue(TEXT("...and the button goes on filling"), FMath::IsNearlyEqual(Held.SlateProgress(), 0.6f, 0.02f) && EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Pressed));
	Button->TellActionProgress(0.f);
	Button->TellActionReleased();
	Button->AdvanceHoldRewind(1.f);
	TestTrue(TEXT("Let go after it: empty, not pressed, no click"), !Held.Fill->IsVisible() && Held.Clicks == 0 && !EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Pressed));
	HoldActionFor(0.5f);
	TestFalse(TEXT("A key that is up fills nothing"), Held.Fill->IsVisible());
	Button->TellActionPressed();
	Held.Press();
	HoldActionFor(0.5f);
	TestFalse(TEXT("The mouse holds it as well: one of the two counts"), Held.Fill->IsVisible());
	Held.Release();
	Button->TellActionReleased();
	Button->AdvanceHoldRewind(1.f);
	Button->TellActionPressed();
	HoldActionFor(1.1f);
	TestEqual(TEXT("The button's own time clicks it, once"), Held.Clicks, 1);
	TestFalse(TEXT("...and the fill is gone"), Held.Fill->IsVisible());
	TestFalse(TEXT("...and it no longer looks pressed, though nobody tells it so"), EnumHasAnyFlags(Button->GetStateFlags(), EPrismWidgetState::Pressed));
	AddExpectedMessage(TEXT("InputActionIgnored"), ELogVerbosity::Warning, EAutomationExpectedErrorFlags::Contains, 1);
	Button->TriggerAction();
	Button->TriggerAction();
	TestEqual(TEXT("An action without a Hold trigger does nothing, and says so once"), Held.Clicks, 1);
	return true;
}

#endif
