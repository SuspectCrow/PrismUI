#include "Blueprint/UserWidget.h"
#include "CommonInputSettings.h"
#include "ICommonInputModule.h"
#include "Components/WrapBox.h"
#include "Components/PanelWidget.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Input/UIActionBindingHandle.h"
#include "Input/NavigationReply.h"
#include "Tests/PrismDialogTestListener.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismDialog.h"
#include "Styles/PrismDialogStyle.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismShowDialog.h"
#include "Tests/PrismTestListEntry.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Lets the tests treat a dialog as one Show put on the viewport, without a viewport. */
struct FPrismDialogTestAccess
{
	static void SetRemoveWhenClosed(UPrismDialog& Dialog) { Dialog.bRemoveWhenClosed = true; }

	/** The countdown Show gives a dialog, without a viewport or a stack. */
	static void SetTimeout(UPrismDialog& Dialog, float Seconds, FName ButtonId) { Dialog.SetTimeout(Seconds, ButtonId); }

	/** What the countdown does when the clock is this long after its start. */
	static void AdvanceCountdown(UPrismDialog& Dialog, double SecondsAfterStart) { Dialog.UpdateCountdown(Dialog.CountdownEnd - Dialog.TimeoutSeconds + SecondsAfterStart); }

	static bool IsCounting(const UPrismDialog& Dialog) { return Dialog.CountdownTicker.IsValid(); }
};

namespace PrismDialogTestsPrivate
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

	FPrismDialogButton MakeButton(const TCHAR* Id, EPrismButtonVariant Variant, bool bCancel = false, bool bFocused = false)
	{
		FPrismDialogButton Button;
		Button.Id = Id;
		Button.Label = FText::FromString(Id);
		Button.Variant = Variant;
		Button.bCancel = bCancel;
		Button.bFocused = bFocused;
		return Button;
	}

	/**
	 * A game loads CommonUI's input settings when its first player starts; a test has no player. A dialog handles
	 * Back, and CommonUI reads those settings for it when the dialog is constructed.
	 */
	void LoadCommonInputSettings()
	{
		ICommonInputModule::GetSettings().LoadData();
	}

	/** A Yes (Primary) and No (Secondary, Cancel) dialog, with its Slate widget made. */
	UPrismDialog* MakeYesNo(UWorld* World)
	{
		LoadCommonInputSettings();
		UPrismDialog* Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
		Dialog->SetContent(FText::FromString(TEXT("Quit?")), FText::FromString(TEXT("Unsaved progress is <Primary>lost</>.")),
			{ MakeButton(TEXT("Yes"), EPrismButtonVariant::Primary), MakeButton(TEXT("No"), EPrismButtonVariant::Secondary, /*bCancel*/ true) });
		Dialog->TakeWidget();
		return Dialog;
	}

	/** "Keep" and "Revert ({Seconds})" (Cancel), under a body that counts too. */
	void SetKeepRevert(UPrismDialog& Dialog)
	{
		FPrismDialogButton Revert = MakeButton(TEXT("Revert"), EPrismButtonVariant::Secondary, /*bCancel*/ true);
		Revert.Label = FText::FromString(TEXT("Revert ({Seconds})"));
		Dialog.SetContent(FText::FromString(TEXT("Keep these changes?")), FText::FromString(TEXT("Back in {Seconds} {Seconds}|plural(one=second,other=seconds).")),
			{ MakeButton(TEXT("Keep"), EPrismButtonVariant::Primary), Revert });
	}

	UPrismDialog* MakeKeepRevert(UWorld* World, float Seconds, FName TimeoutButtonId)
	{
		LoadCommonInputSettings();
		UPrismDialog* Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
		SetKeepRevert(*Dialog);
		FPrismDialogTestAccess::SetTimeout(*Dialog, Seconds, TimeoutButtonId);
		return Dialog;
	}

	FString LabelOf(const UPrismDialog& Dialog, FName ButtonId)
	{
		const UPrismButton* Button = Dialog.GetButton(ButtonId);
		return Button ? Button->GetLabelText().ToString() : FString();
	}

	/** The first widget in a Slate tree whose type name contains Part. */
	TSharedPtr<SWidget> FindByType(const TSharedRef<SWidget>& Root, const TCHAR* Part)
	{
		if (Root->GetType().ToString().Contains(Part))
		{
			return Root;
		}
		FChildren* Children = Root->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			if (TSharedPtr<SWidget> Found = FindByType(Children->GetChildAt(Index), Part))
			{
				return Found;
			}
		}
		return nullptr;
	}

	/** Presses and releases Enter (an accept key) on the button's Slate button: a real click, as CommonUI sends it. */
	void Click(UPrismButton* Button)
	{
		if (const TSharedPtr<SWidget> Inner = FindByType(Button->TakeWidget(), TEXT("Button")))
		{
			const FKeyEvent Enter(EKeys::Enter, FModifierKeysState(), 0, false, 0, 0);
			Inner->OnKeyDown(FGeometry(), Enter);
			Inner->OnKeyUp(FGeometry(), Enter);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogLayoutTest, "PrismUI.Widgets.Dialog.Layout", PrismTests::Flags)
bool FPrismDialogLayoutTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	UPrismDialog* Dialog = MakeYesNo(World);
	if (!TestTrue(TEXT("The ready layout has a title, a body and a button panel"), Dialog->GetTitleText() && Dialog->GetBodyText() && Dialog->GetButtonPanel()))
	{
		return false;
	}
	TestEqual(TEXT("The title shows the Title"), Dialog->GetTitleText()->GetText().ToString(), FString(TEXT("Quit?")));
	TestTrue(TEXT("The body is rich text and wraps"), Dialog->GetBodyText()->GetText().ToString().Contains(TEXT("<Primary>")) && Dialog->GetBodyText()->GetAutoWrapText());
	TestEqual(TEXT("A button for each entry, in order"), Dialog->GetButtonPanel()->GetChildrenCount(), 2);
	UPrismButton* Yes = Dialog->GetButton(TEXT("Yes"));
	UPrismButton* No = Dialog->GetButton(TEXT("No"));
	if (!TestTrue(TEXT("Each Id has its button"), Yes && No))
	{
		return false;
	}
	TestTrue(TEXT("...in the panel's order"), Dialog->GetButtonPanel()->GetChildAt(0) == Yes && Dialog->GetButtonPanel()->GetChildAt(1) == No);
	TestEqual(TEXT("Buttons carry their labels"), No->GetLabelText().ToString(), FString(TEXT("No")));
	TestNull(TEXT("An unknown Id has no button"), Dialog->GetButton(TEXT("Maybe")));

	// Focus starts on the Focused entry, else the first Primary, else the first.
	TestEqual(TEXT("Focus starts on the first Primary"), Dialog->GetFocusedButtonId(), FName(TEXT("Yes")));
	TestTrue(TEXT("...which is CommonUI's focus target"), Dialog->GetDesiredFocusTarget() == Yes);
	Dialog->SetContent(FText::GetEmpty(), FText::FromString(TEXT("Body")), { MakeButton(TEXT("A"), EPrismButtonVariant::Secondary), MakeButton(TEXT("B"), EPrismButtonVariant::Danger, false, /*bFocused*/ true), MakeButton(TEXT("C"), EPrismButtonVariant::Primary) });
	TestEqual(TEXT("A Focused entry wins"), Dialog->GetFocusedButtonId(), FName(TEXT("B")));
	TestEqual(TEXT("New content makes the buttons anew"), Dialog->GetButtonPanel()->GetChildrenCount(), 3);
	TestEqual(TEXT("An empty title is collapsed"), Dialog->GetTitleText()->GetVisibility(), ESlateVisibility::Collapsed);
	TestEqual(TEXT("No Cancel entry: no Id for Back"), Dialog->GetCancelButtonId(), FName());
	Dialog->SetContent(FText::GetEmpty(), FText::GetEmpty(), { MakeButton(TEXT("A"), EPrismButtonVariant::Secondary), MakeButton(TEXT("B"), EPrismButtonVariant::Ghost) });
	TestEqual(TEXT("Without Focused or Primary, the first button"), Dialog->GetFocusedButtonId(), FName(TEXT("A")));

	// While open, input goes to the UI alone, and navigation stops at the dialog's edge.
	const TOptional<FUIInputConfig> Config = Dialog->GetDesiredInputConfig();
	TestTrue(TEXT("The dialog asks for menu input"), Config.IsSet() && Config->GetInputMode() == ECommonInputMode::Menu);
	const TSharedRef<SWidget> Slate = Dialog->TakeWidget();
	for (const EUINavigation Direction : { EUINavigation::Up, EUINavigation::Down, EUINavigation::Left, EUINavigation::Right, EUINavigation::Next, EUINavigation::Previous })
	{
		const FNavigationEvent Event(FModifierKeysState(), 0, Direction, ENavigationGenesis::Controller);
		TestEqual(*FString::Printf(TEXT("Navigation %d stops at the dialog's edge"), static_cast<int32>(Direction)), Slate->OnNavigation(FGeometry(), Event).GetBoundaryRule(), EUINavigationRule::Stop);
	}
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogResultTest, "PrismUI.Widgets.Dialog.Result", PrismTests::Flags)
bool FPrismDialogResultTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	TStrongObjectPtr<UPrismDialogTestListener> Listener(NewObject<UPrismDialogTestListener>());

	// A click reports its button's Id once and closes the dialog.
	UPrismDialog* Dialog = MakeYesNo(World);
	Dialog->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	Dialog->ActivateWidget();
	Click(Dialog->GetButton(TEXT("Yes")));
	TestEqual(TEXT("Clicking Yes reports Yes"), Listener->Results, TArray<FName>{ TEXT("Yes") });
	TestTrue(TEXT("...and the dialog is done"), Dialog->IsResultChosen() && !Dialog->IsActivated());
	Click(Dialog->GetButton(TEXT("No")));
	Dialog->Choose(TEXT("No"));
	TestEqual(TEXT("Later clicks report nothing"), Listener->Results.Num(), 1);
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);

	// Back chooses the Cancel button.
	Listener->Results.Reset();
	Dialog = MakeYesNo(World);
	Dialog->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	Dialog->ActivateWidget();
	Dialog->Choose(TEXT("Maybe"));
	TestEqual(TEXT("An Id that is not a button is ignored"), Listener->Results.Num(), 0);
	const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
	TestTrue(TEXT("Back (Escape) reaching the dialog is taken"), Dialog->TakeWidget()->OnKeyDown(FGeometry(), Escape).IsEventHandled());
	TestEqual(TEXT("Back chooses the Cancel button"), Listener->Results, TArray<FName>{ TEXT("No") });
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);

	// Without a Cancel button the dialog keeps Back: nothing behind it reacts, and it stays open.
	Listener->Results.Reset();
	LoadCommonInputSettings();
	Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
	Dialog->SetContent(FText::FromString(TEXT("Saved")), FText::GetEmpty(), { MakeButton(TEXT("Ok"), EPrismButtonVariant::Primary) });
	Dialog->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	Dialog->TakeWidget();
	Dialog->ActivateWidget();
	const FKeyEvent GamepadBack(EKeys::Gamepad_FaceButton_Right, FModifierKeysState(), 0, false, 0, 0);
	TestTrue(TEXT("Without Cancel, Back (the gamepad's B / circle) is still taken"), Dialog->TakeWidget()->OnKeyDown(FGeometry(), GamepadBack).IsEventHandled());
	TestTrue(TEXT("...and so is CommonUI's Back action"), Dialog->NativeOnHandleBackAction());
	TestTrue(TEXT("...and changes nothing"), Listener->Results.IsEmpty() && Dialog->IsActivated() && !Dialog->IsResultChosen());
	Dialog->DeactivateWidget();
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogLookTest, "PrismUI.Widgets.Dialog.Look", PrismTests::Flags)
bool FPrismDialogLookTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	UPrismDialog* Dialog = MakeYesNo(World);
	UPrismShape* Backdrop = Dialog->GetBackdrop();
	UPrismShape* Panel = Cast<UPrismShape>(Dialog->GetPanel());
	if (!TestTrue(TEXT("The ready layout has a backdrop and a panel"), Backdrop && Panel))
	{
		return false;
	}

	// The default look: the theme's Overlay behind, a raised panel no wider than 480, a small heading.
	const FPrismDialogLook Default;
	TestTrue(TEXT("The backdrop is the theme's Overlay"), Backdrop->GetAppearance().Fills.Num() == 1 && Backdrop->GetAppearance().Fills[0].Color.Token == FName(TEXT("Overlay")));
	TestTrue(TEXT("The backdrop takes the clicks meant for the screen behind"), Backdrop->GetVisibility() == ESlateVisibility::Visible);
	TestEqual(TEXT("The panel is the elevated surface"), Panel->GetAppearance().Fills[0].Color.Token, FName(TEXT("Surface.Elevated")));
	TestTrue(TEXT("...at most 480 wide"), Panel->GetSizeConstraints().bOverrideMaxWidth && FMath::IsNearlyEqual(Panel->GetSizeConstraints().MaxWidth, 480.f));
	TestEqual(TEXT("The title is a small heading"), Dialog->GetTitleText()->GetTypography(), FName(TEXT("Heading.Small")));
	TestEqual(TEXT("The body is medium body text"), Dialog->GetBodyText()->GetTypography(), Default.BodyTypography);
	const UWrapBox* Row = Cast<UWrapBox>(Dialog->GetButtonPanel());
	if (!TestNotNull(TEXT("The buttons wrap"), Row))
	{
		return false;
	}
	TestTrue(TEXT("Buttons sit 8 apart"), Row->GetInnerSlotPadding().Equals(FVector2D(8.)));

	// A look of the widget's own, then a style asset over it.
	FPrismDialogLook Own;
	Own.ButtonSpacing = 20.f;
	Own.TitleTypography = TEXT("Heading.Large");
	Own.Backdrop.BackgroundBlur = 12.f;
	Dialog->SetLook(Own);
	TestTrue(TEXT("Set Look spaces the buttons"), Row->GetInnerSlotPadding().Equals(FVector2D(20.)));
	TestEqual(TEXT("...styles the title"), Dialog->GetTitleText()->GetTypography(), FName(TEXT("Heading.Large")));
	TestEqual(TEXT("...and can blur the game behind"), Backdrop->GetAppearance().BackgroundBlur, 12.f);
	UPrismDialogStyle* Style = NewObject<UPrismDialogStyle>(GetTransientPackage());
	Style->Look.PanelMaxWidth = 640.f;
	Dialog->SetStyle(Style);
	TestTrue(TEXT("A style asset takes over"), FMath::IsNearlyEqual(Panel->GetSizeConstraints().MaxWidth, 640.f) && Row->GetInnerSlotPadding().Equals(FVector2D(8.)));
	Dialog->SynchronizeProperties();
	TestTrue(TEXT("...and survives a sync"), FMath::IsNearlyEqual(Panel->GetSizeConstraints().MaxWidth, 640.f));
	Dialog->SetStyle(nullptr);
	TestEqual(TEXT("No style returns to the widget's look"), Dialog->GetTitleText()->GetTypography(), FName(TEXT("Heading.Large")));
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogMotionTest, "PrismUI.Widgets.Dialog.Motion", PrismTests::Flags)
bool FPrismDialogMotionTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}

	// Opening fades in and grows the panel over the theme's Duration.Normal (0.18 s).
	UPrismDialog* Dialog = MakeYesNo(World);
	FPrismDialogTestAccess::SetRemoveWhenClosed(*Dialog);
	Dialog->ActivateWidget();
	TestEqual(TEXT("A dialog opens from hidden"), Dialog->GetMotionProgress(), 0.f);
	TestEqual(TEXT("...fully see-through"), Dialog->GetRenderOpacity(), 0.f);
	TestTrue(TEXT("...with the panel a little small"), FMath::IsNearlyEqual(Dialog->GetPanel()->GetRenderTransform().Scale.X, 0.96f, 0.001f));
	TestFalse(TEXT("Half way it is not done"), Dialog->AdvanceMotion(0.09f));
	TestTrue(TEXT("...and part shown"), Dialog->GetMotionProgress() > 0.f && Dialog->GetMotionProgress() < 1.f);
	TestTrue(TEXT("After the duration it is done"), Dialog->AdvanceMotion(0.1f));
	TestTrue(TEXT("...fully shown at full size"), Dialog->GetRenderOpacity() == 1.f && FMath::IsNearlyEqual(Dialog->GetPanel()->GetRenderTransform().Scale.X, 1.f));

	// Closing: the screen behind takes clicks at once; the dialog fades out over it, then leaves.
	Dialog->Choose(TEXT("Yes"));
	TestTrue(TEXT("A chosen dialog on the viewport is closing"), Dialog->IsClosing());
	TestEqual(TEXT("...and takes no clicks"), Dialog->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestTrue(TEXT("The fade out ends"), Dialog->AdvanceMotion(1.f));
	TestTrue(TEXT("...hidden, and the dialog is gone"), !Dialog->IsClosing() && Dialog->GetMotionProgress() == 0.f);
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);

	// A zero duration shows it at once.
	Dialog = MakeYesNo(World);
	FPrismDialogLook Instant;
	Instant.Transition.Duration = FPrismScalar(0.f);
	Dialog->SetLook(Instant);
	Dialog->ActivateWidget();
	TestEqual(TEXT("No duration: shown at once"), Dialog->GetMotionProgress(), 1.f);
	Dialog->DeactivateWidget();
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogCountdownTest, "PrismUI.Widgets.Dialog.Countdown", PrismTests::Flags)
bool FPrismDialogCountdownTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;
	using FAccess = FPrismDialogTestAccess;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	TStrongObjectPtr<UPrismDialogTestListener> Listener(NewObject<UPrismDialogTestListener>());
	// The Slate widget is held while a dialog is used: letting it go ends the dialog, and its countdown.
	TSharedPtr<SWidget> Slate;
	const auto Open = [&Listener, &Slate](UPrismDialog* Dialog)
	{
		Listener->Results.Reset();
		Dialog->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
		Slate = Dialog->TakeWidget();
		Dialog->ActivateWidget();
		return Dialog;
	};

	// The seconds left show in the label and the body, second by second, on the same buttons.
	UPrismDialog* Dialog = MakeKeepRevert(World, 10.f, TEXT("Revert"));
	TestEqual(TEXT("Before it opens the label shows the whole time"), LabelOf(*Dialog, TEXT("Revert")), FString(TEXT("Revert (10)")));
	TestFalse(TEXT("...and nothing counts yet"), FAccess::IsCounting(*Dialog));
	Open(Dialog);
	TestTrue(TEXT("Opening starts the countdown"), FAccess::IsCounting(*Dialog));
	const UPrismButton* Revert = Dialog->GetButton(TEXT("Revert"));
	FAccess::AdvanceCountdown(*Dialog, 0.0);
	TestEqual(TEXT("It starts at the whole time"), LabelOf(*Dialog, TEXT("Revert")), FString(TEXT("Revert (10)")));
	FAccess::AdvanceCountdown(*Dialog, 1.2);
	TestEqual(TEXT("After 1.2 seconds 9 are left, rounded up"), LabelOf(*Dialog, TEXT("Revert")), FString(TEXT("Revert (9)")));
	TestEqual(TEXT("...in the body too"), Dialog->GetBodyText()->GetText().ToString(), FString(TEXT("Back in 9 seconds.")));
	TestTrue(TEXT("...on the same button, which keeps focus"), Dialog->GetButton(TEXT("Revert")) == Revert);
	TestEqual(TEXT("A label without {Seconds} stays"), LabelOf(*Dialog, TEXT("Keep")), FString(TEXT("Keep")));
	FAccess::AdvanceCountdown(*Dialog, 9.5);
	TestEqual(TEXT("The last second is one, in its own plural form"), Dialog->GetBodyText()->GetText().ToString(), FString(TEXT("Back in 1 second.")));
	TestTrue(TEXT("...and nothing was chosen so far"), Listener->Results.IsEmpty() && Dialog->IsActivated());

	// Out of time: the timeout's button is chosen as a click would, once.
	FAccess::AdvanceCountdown(*Dialog, 10.0);
	TestEqual(TEXT("Out of time reports the timeout's button"), Listener->Results, TArray<FName>{ TEXT("Revert") });
	TestTrue(TEXT("...and closes the dialog"), Dialog->IsResultChosen() && !Dialog->IsActivated());
	TestFalse(TEXT("...and stops counting"), FAccess::IsCounting(*Dialog));

	// An answer ends the countdown; so does closing without one, which reports nothing.
	Dialog = Open(MakeKeepRevert(World, 10.f, TEXT("Revert")));
	Click(Dialog->GetButton(TEXT("Keep")));
	TestTrue(TEXT("An answer ends the countdown"), !FAccess::IsCounting(*Dialog) && Listener->Results == TArray<FName>{ TEXT("Keep") });
	Dialog = MakeKeepRevert(World, 10.f, TEXT("Revert"));
	FAccess::SetRemoveWhenClosed(*Dialog);
	Open(Dialog)->DeactivateWidget();
	TestTrue(TEXT("Closed by code, it stops and reports nothing"), !FAccess::IsCounting(*Dialog) && Listener->Results.IsEmpty());
	Dialog = Open(MakeKeepRevert(World, 10.f, TEXT("Revert")));
	Slate.Reset();
	TestTrue(TEXT("Gone from the screen, it stops and reports nothing"), !FAccess::IsCounting(*Dialog) && Listener->Results.IsEmpty());

	// The button it chooses: the Id's; the Cancel button without an Id or with a wrong one.
	AddExpectedMessage(TEXT("TimeoutButtonId=Maybe Result=NoSuchButton"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	struct FTimeoutCase { FName Given; FName Chosen; };
	for (const FTimeoutCase& Case : { FTimeoutCase{ TEXT("Keep"), TEXT("Keep") }, FTimeoutCase{ NAME_None, TEXT("Revert") }, FTimeoutCase{ TEXT("Maybe"), TEXT("Revert") } })
	{
		Dialog = Open(MakeKeepRevert(World, 3.f, Case.Given));
		FAccess::AdvanceCountdown(*Dialog, 3.0);
		TestEqual(*FString::Printf(TEXT("Timeout Button Id %s chooses %s"), *Case.Given.ToString(), *Case.Chosen.ToString()), Listener->Results, TArray<FName>{ Case.Chosen });
	}

	// Without a button to choose there is no countdown; without a countdown a text is shown as it was written.
	AddExpectedMessage(TEXT("Result=NoCountdown"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
	Dialog->SetContent(FText::GetEmpty(), FText::FromString(TEXT("Body")), { MakeButton(TEXT("Ok"), EPrismButtonVariant::Primary) });
	FAccess::SetTimeout(*Dialog, 3.f, NAME_None);
	Open(Dialog);
	TestFalse(TEXT("No button to choose: no countdown"), FAccess::IsCounting(*Dialog));
	Dialog = Open(MakeKeepRevert(World, 0.f, NAME_None));
	TestFalse(TEXT("0 seconds: no countdown"), FAccess::IsCounting(*Dialog));
	TestEqual(TEXT("...and the label is left alone"), LabelOf(*Dialog, TEXT("Revert")), FString(TEXT("Revert ({Seconds})")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogCountdownClockTest, "PrismUI.Widgets.Dialog.CountdownClock", PrismTests::Flags)
bool FPrismDialogCountdownClockTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	// By itself, on the real clock: nothing here moves the countdown.
	constexpr float Seconds = 0.4f;
	constexpr double GiveUpSeconds = 10.0;
	TStrongObjectPtr<UPrismDialogTestListener> Listener(NewObject<UPrismDialogTestListener>());
	TStrongObjectPtr<UPrismDialog> Dialog(MakeKeepRevert(World, Seconds, TEXT("Revert")));
	const TSharedRef<SWidget> Slate = Dialog->TakeWidget();
	Dialog->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	const double Start = FPlatformTime::Seconds();
	Dialog->ActivateWidget();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Listener, Dialog, Slate, Start]()
	{
		const double Elapsed = FPlatformTime::Seconds() - Start;
		if (Listener->Results.IsEmpty() && Elapsed < GiveUpSeconds)
		{
			return false;
		}
		TestEqual(TEXT("The countdown runs out by itself"), Listener->Results, TArray<FName>{ TEXT("Revert") });
		TestTrue(TEXT("...not before its time"), Elapsed >= Seconds);
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogReuseTest, "PrismUI.Widgets.Dialog.Reuse", PrismTests::Flags)
bool FPrismDialogReuseTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;
	using FAccess = FPrismDialogTestAccess;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialog in"), World))
	{
		return false;
	}
	// A CommonUI stack keeps a dialog it closed, lets its Slate widget go and shows the same object for the next
	// question. Here by hand: a stack's own work runs as Slate ticks, which a test does not do.
	TStrongObjectPtr<UPrismDialogTestListener> Listener(NewObject<UPrismDialogTestListener>());
	TStrongObjectPtr<UPrismDialog> Dialog(MakeKeepRevert(World, 10.f, TEXT("Revert")));
	Dialog->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	{
		const TSharedRef<SWidget> FirstSlate = Dialog->TakeWidget();
		Dialog->ActivateWidget();
		FAccess::AdvanceCountdown(*Dialog, 10.0);
	}
	TestEqual(TEXT("The first question is answered"), Listener->Results, TArray<FName>{ TEXT("Revert") });

	const TSharedRef<SWidget> Slate = Dialog->TakeWidget();
	SetKeepRevert(*Dialog);
	FAccess::SetTimeout(*Dialog, 5.f, TEXT("Revert"));
	TestFalse(TEXT("Shown again, it has no answer yet"), Dialog->IsResultChosen());
	Dialog->ActivateWidget();
	TestTrue(TEXT("...and counts from its own time"), FAccess::IsCounting(*Dialog) && LabelOf(*Dialog, TEXT("Revert")) == TEXT("Revert (5)"));
	Click(Dialog->GetButton(TEXT("Keep")));
	TestEqual(TEXT("...and answers"), Listener->Results, TArray<FName>{ TEXT("Revert"), TEXT("Keep") });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDialogNodesTest, "PrismUI.Widgets.Dialog.Nodes", PrismTests::Flags)
bool FPrismDialogNodesTest::RunTest(const FString& Parameters)
{
	using namespace PrismDialogTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the dialogs in"), World))
	{
		return false;
	}
	LoadCommonInputSettings();

	// The confirm's two buttons: Yes leads and has focus, No is what Back answers; empty labels say Yes and No.
	const TArray<FPrismDialogButton> Defaults = UPrismShowConfirmAction::MakeButtons(FText::GetEmpty(), FText::GetEmpty());
	if (!TestEqual(TEXT("A confirm has two buttons"), Defaults.Num(), 2))
	{
		return false;
	}
	TestTrue(TEXT("Yes: Primary, focused, labelled Yes"), Defaults[0].Id == UPrismShowConfirmAction::YesId && Defaults[0].Variant == EPrismButtonVariant::Primary && Defaults[0].bFocused && Defaults[0].Label.ToString() == TEXT("Yes"));
	TestTrue(TEXT("No: Secondary, Cancel, labelled No"), Defaults[1].Id == UPrismShowConfirmAction::NoId && Defaults[1].Variant == EPrismButtonVariant::Secondary && Defaults[1].bCancel && Defaults[1].Label.ToString() == TEXT("No"));
	const TArray<FPrismDialogButton> Worded = UPrismShowConfirmAction::MakeButtons(FText::FromString(TEXT("Quit")), FText::FromString(TEXT("Stay")));
	TestTrue(TEXT("Given labels replace them"), Worded[0].Label.ToString() == TEXT("Quit") && Worded[1].Label.ToString() == TEXT("Stay"));

	// The nodes on a CommonUI stack, which then owns the dialog. Activating and removing its screens is the stack's
	// work and runs as Slate ticks, which a test does not do: here only what the dialog nodes do is checked.
	UPrismTestListHost* Host = CreateWidget<UPrismTestListHost>(World, UPrismTestListHost::StaticClass());
	UCommonActivatableWidgetStack* Stack = Host->WidgetTree->ConstructWidget<UCommonActivatableWidgetStack>(UCommonActivatableWidgetStack::StaticClass(), TEXT("Stack"));
	Host->WidgetTree->RootWidget = Stack;
	Stack->SetTransitionDuration(0.f);
	Host->TakeWidget();
	TStrongObjectPtr<UPrismDialogTestListener> Listener(NewObject<UPrismDialogTestListener>());

	TStrongObjectPtr<UPrismShowDialogAction> DialogNode(UPrismShowDialogAction::ShowPrismDialog(Host, FText::FromString(TEXT("Save?")), FText::GetEmpty(),
		{ MakeButton(TEXT("Save"), EPrismButtonVariant::Primary), MakeButton(TEXT("Discard"), EPrismButtonVariant::Danger), MakeButton(TEXT("Cancel"), EPrismButtonVariant::Ghost, true) },
		nullptr, Stack, nullptr));
	DialogNode->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	DialogNode->Activate();
	UPrismDialog* Dialog = DialogNode->GetDialog();
	if (!TestNotNull(TEXT("Show Prism Dialog opens a dialog on the stack"), Dialog))
	{
		return false;
	}
	TestTrue(TEXT("...added to the stack"), Stack->GetWidgetList().Contains(Dialog));
	TestTrue(TEXT("...with the given content"), Dialog->GetTitle().ToString() == TEXT("Save?") && Dialog->GetButtons().Num() == 3 && Dialog->GetButton(TEXT("Discard")) != nullptr);
	Dialog->Choose(TEXT("Discard"));
	TestEqual(TEXT("On Result gives the chosen Id"), Listener->Results, TArray<FName>{ TEXT("Discard") });

	Listener->Results.Reset();
	TStrongObjectPtr<UPrismShowConfirmAction> ConfirmNode(UPrismShowConfirmAction::ShowPrismConfirm(Host, FText::FromString(TEXT("Quit?")), FText::GetEmpty(), FText::GetEmpty(), FText::GetEmpty(), nullptr, Stack, nullptr));
	ConfirmNode->Yes.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleYes);
	ConfirmNode->No.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleNo);
	ConfirmNode->Activate();
	Dialog = ConfirmNode->GetDialog();
	if (!TestNotNull(TEXT("Show Prism Confirm opens a dialog"), Dialog))
	{
		return false;
	}
	Dialog->NativeOnHandleBackAction();
	TestEqual(TEXT("Back goes on from No"), Listener->Results, TArray<FName>{ TEXT("No") });

	Listener->Results.Reset();
	ConfirmNode.Reset(UPrismShowConfirmAction::ShowPrismConfirm(Host, FText::FromString(TEXT("Quit?")), FText::GetEmpty(), FText::GetEmpty(), FText::GetEmpty(), nullptr, Stack, nullptr));
	ConfirmNode->Yes.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleYes);
	ConfirmNode->Activate();
	Click(ConfirmNode->GetDialog()->GetButton(UPrismShowConfirmAction::YesId));
	TestEqual(TEXT("Clicking Yes goes on from Yes"), Listener->Results, TArray<FName>{ TEXT("Yes") });

	// The node hands its timeout to the dialog. A dialog closed without an answer lets go of its node: the stack uses
	// the same dialog for the next question, whose answer is not this node's.
	Listener->Results.Reset();
	FPrismDialogButton Counting = MakeButton(TEXT("Revert"), EPrismButtonVariant::Secondary, true);
	Counting.Label = FText::FromString(TEXT("Revert ({Seconds})"));
	DialogNode.Reset(UPrismShowDialogAction::ShowPrismDialog(Host, FText::FromString(TEXT("Keep?")), FText::GetEmpty(), { Counting }, nullptr, Stack, nullptr, 7.f, TEXT("Revert")));
	DialogNode->OnResult.AddDynamic(Listener.Get(), &UPrismDialogTestListener::HandleResult);
	DialogNode->Activate();
	Dialog = DialogNode->GetDialog();
	TestEqual(TEXT("The node's timeout reaches the dialog"), LabelOf(*Dialog, TEXT("Revert")), FString(TEXT("Revert (7)")));
	static_cast<UWidget*>(Dialog)->ReleaseSlateResources(true);
	Dialog->Choose(TEXT("Revert"));
	TestTrue(TEXT("A dialog that left without an answer no longer reaches its node"), Listener->Results.IsEmpty());

	// A second dialog on the same stack is added after (above) the first.
	UPrismDialog* First = UPrismDialog::Show(Host, FText::FromString(TEXT("First")), FText::GetEmpty(), { MakeButton(TEXT("Ok"), EPrismButtonVariant::Primary) }, nullptr, Stack);
	UPrismDialog* Second = UPrismDialog::Show(Host, FText::FromString(TEXT("Second")), FText::GetEmpty(), { MakeButton(TEXT("Ok"), EPrismButtonVariant::Primary) }, nullptr, Stack);
	const TArray<UCommonActivatableWidget*>& List = Stack->GetWidgetList();
	TestTrue(TEXT("A later dialog goes above an earlier one on the stack"), List.Find(First) != INDEX_NONE && List.Find(Second) > List.Find(First));

	static_cast<UWidget*>(Host)->ReleaseSlateResources(true);
	return true;
}

#endif
