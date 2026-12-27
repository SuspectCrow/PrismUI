#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/Button.h"
#include "Components/MenuAnchor.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeAssets.h"
#include "Core/PrismThemeLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "ICommonInputModule.h"
#include "CommonInputSettings.h"
#include "InputCoreTypes.h"
#include "Slate/SPrismSlider.h"
#include "Sound/SoundBase.h"
#include "Styles/PrismStyleAsset.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestHoldButton.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismKeySelector.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismSlider.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismTabBar.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSoundTestsPrivate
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

	/** The theme's sounds in memory now: a sound that is still loading is silent. Returns how many there are. */
	int32 LoadThemeSounds()
	{
		int32 Loaded = 0;
		TArray<FName> Tokens;
		const UPrismTheme* Theme = FPrismThemeRegistry::GetDefaultTheme();
		Theme->GetSoundTokens(Tokens);
		for (const FName Token : Tokens)
		{
			Loaded += Theme->FindSound(Token)->LoadSynchronous() ? 1 : 0;
		}
		return Loaded;
	}

	/** Clicks a button as Slate reports it to CommonUI. */
	void Click(const UCommonButtonBase* Button)
	{
		if (UButton* Root = Button ? Cast<UButton>(Button->WidgetTree->RootWidget) : nullptr)
		{
			Root->OnPressed.Broadcast();
			Root->OnReleased.Broadcast();
			Root->OnClicked.Broadcast();
		}
	}

	template <typename WidgetType>
	WidgetType* Make(UWorld* World)
	{
		WidgetType* Widget = CreateWidget<WidgetType>(World, WidgetType::StaticClass());
		if (Widget)
		{
			Widget->TakeWidget();
		}
		return Widget;
	}

	UPrismDialog* MakeDialog(UWorld* World)
	{
		ICommonInputModule::GetSettings().LoadData();
		UPrismDialog* Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
		FPrismDialogButton Yes;
		Yes.Id = TEXT("Yes");
		Yes.Label = INVTEXT("Yes");
		FPrismDialogButton No;
		No.Id = TEXT("No");
		No.Label = INVTEXT("No");
		No.bCancel = true;
		Dialog->SetContent(INVTEXT("Quit?"), FText::GetEmpty(), { Yes, No });
		Dialog->TakeWidget();
		return Dialog;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeSoundsTest, "PrismUI.Theme.Sounds", PrismTests::Flags)
bool FPrismThemeSoundsTest::RunTest(const FString& Parameters)
{
	using namespace PrismSoundTestsPrivate;

	TestEqual(TEXT("The default theme's nine sounds exist"), LoadThemeSounds(), 9);
	const TArray<FName> Options = UPrismThemeLibrary::GetSoundTokenOptions();
	TestTrue(TEXT("The details panel offers them, and none"), Options.Contains(TEXT("Sound.Notify")) && Options.Contains(FName()));

	// Inheritance: a child theme changes one sound, silences one and has the rest from its parent.
	UPrismTheme* Base = UPrismTheme::GetBuiltInTheme();
	UPrismTheme* Child = NewObject<UPrismTheme>(GetTransientPackage());
	Child->Parent = Base;
	Child->Sounds.Add(TEXT("Sound.Click"), *Base->FindSound(TEXT("Sound.Toggle")));
	Child->Sounds.Add(TEXT("Sound.Hover"), nullptr);
	TestTrue(TEXT("A child theme's own sound is used"), *Child->FindSound(TEXT("Sound.Click")) == *Base->FindSound(TEXT("Sound.Toggle")));
	TestTrue(TEXT("...and the parent's for the others"), Child->FindSound(TEXT("Sound.Back")) == Base->FindSound(TEXT("Sound.Back")));

	UWorld* World = FindAnyWorld();
	UPrismTestHoldButton* Button = World ? Make<UPrismTestHoldButton>(World) : nullptr;
	if (!TestNotNull(TEXT("A widget to play for"), Button))
	{
		return false;
	}
	PrismSounds::FScopedRecorder Recorder;
	const uint32 CountBefore = PrismSounds::GetPlayCount();
	UPrismThemeLibrary::PlayThemeSound(Button, TEXT("Sound.Error"));
	TestEqual(TEXT("Play Theme Sound plays a token"), Recorder.Take(), FString(TEXT("Sound.Error")));
	UPrismThemeLibrary::PlayThemeSound(Button, TEXT("Sound.Nothing"));
	UPrismThemeLibrary::PlayThemeSound(Button, NAME_None);
	UPrismThemeLibrary::PlayThemeSound(nullptr, TEXT("Sound.Error"));
	TestEqual(TEXT("An unknown token, none and no widget are silent"), Recorder.Take(), FString());
	TestEqual(TEXT("...and do not count"), PrismSounds::GetPlayCount(), CountBefore + 1);

	// The hover sound gives way to a sound that has just played.
	TestFalse(TEXT("Hover right after another sound is left out"), PrismSounds::PlayHover(*Button, TEXT("Sound.Hover")));
	Recorder.Time += 0.2;
	TestTrue(TEXT("...a moment later it plays"), PrismSounds::PlayHover(*Button, TEXT("Sound.Hover")));
	Button->SetThemeOverride(Child);
	Recorder.Time += 0.2;
	TestFalse(TEXT("An empty entry in a child theme silences the parent's"), PrismSounds::PlayHover(*Button, TEXT("Sound.Hover")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismThemeMissingAssetTest, "PrismUI.Theme.MissingAsset", PrismTests::Flags)
bool FPrismThemeMissingAssetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSoundTestsPrivate;

	// An asset that is gone: one warning, and the widgets are not sent back to the theme again and again.
	AddExpectedError(TEXT("Asset=/PrismUI/Sounds/S_NotThere.S_NotThere Result=NotLoaded"), EAutomationExpectedErrorFlags::Contains, 1);
	AddExpectedError(TEXT("S_NotThere"), EAutomationExpectedErrorFlags::Contains, 0);
	UWorld* World = FindAnyWorld();
	TStrongObjectPtr<UPrismTheme> Theme(NewObject<UPrismTheme>(GetTransientPackage()));
	Theme->Parent = UPrismTheme::GetBuiltInTheme();
	Theme->Sounds.Add(TEXT("Sound.Click"), TSoftObjectPtr<USoundBase>(FSoftObjectPath(TEXT("/PrismUI/Sounds/S_NotThere.S_NotThere"))));
	TStrongObjectPtr<UPrismTestHoldButton> Button(World ? CreateWidget<UPrismTestHoldButton>(World, UPrismTestHoldButton::StaticClass()) : nullptr);
	if (!TestTrue(TEXT("A widget with the theme"), Button.IsValid()))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Button->TakeWidget();
	FPrismThemeAssets::Ensure(Theme.Get(), /*bAllowSyncLoad*/ false);
	Button->SetThemeOverride(Theme.Get());
	const int32 ChangesBefore = Button->ThemeChanges;
	const double Start = FPlatformTime::Seconds();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Theme, Button, Slate, ChangesBefore, Start]
	{
		if (FPlatformTime::Seconds() - Start < 1.0)
		{
			return false;
		}
		const int32 Changes = Button->ThemeChanges - ChangesBefore;
		TestTrue(FString::Printf(TEXT("In a second the widget looked at its theme again at most twice (%d)"), Changes), Changes <= 2);
		static_cast<UWidget*>(Button.Get())->ReleaseSlateResources(true);
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismButtonSoundsTest, "PrismUI.Widgets.ButtonSounds", PrismTests::Flags)
bool FPrismButtonSoundsTest::RunTest(const FString& Parameters)
{
	using namespace PrismSoundTestsPrivate;

	UWorld* World = FindAnyWorld();
	LoadThemeSounds();
	UPrismTestHoldButton* Button = World ? Make<UPrismTestHoldButton>(World) : nullptr;
	if (!TestNotNull(TEXT("A button"), Button))
	{
		return false;
	}
	PrismSounds::FScopedRecorder Recorder;
	const FString Silence;

	Click(Button);
	TestEqual(TEXT("A click is heard once"), Recorder.Take(), FString(TEXT("Sound.Click")));
	Button->GetPointer();
	TestEqual(TEXT("The pointer arriving right after is not"), Recorder.Take(), Silence);
	Button->LosePointer();
	Recorder.Time += 1.0;
	Button->GetPointer();
	TestEqual(TEXT("The pointer arriving later is"), Recorder.Take(), FString(TEXT("Sound.Hover")));
	Button->TriggerAction();
	TestEqual(TEXT("The button's input action sounds as a click"), Recorder.Take(), FString(TEXT("Sound.Click")));

	// Clicks that do nothing.
	Recorder.Time += 1.0;
	Button->SetIsLoading(true);
	Click(Button);
	TestEqual(TEXT("A busy button is silent"), Recorder.Take(), Silence);
	Button->SetIsLoading(false);
	Button->SetIsEnabled(false);
	Click(Button);
	Button->GetPointer();
	TestEqual(TEXT("A disabled button is silent"), Recorder.Take(), Silence);
	Button->SetIsEnabled(true);
	Button->SetIsLocked(true);
	Click(Button);
	TestEqual(TEXT("A locked button says no"), Recorder.Take(), FString(TEXT("Sound.Error")));
	Button->SetIsLocked(false);

	// A hold: nothing for a tap, one sound when it is done.
	Button->SetRequiresHold(true);
	Click(Button);
	TestEqual(TEXT("A tap on a button that wants a hold is silent"), Recorder.Take(), Silence);
	UButton* Root = Cast<UButton>(Button->WidgetTree->RootWidget);
	Root->OnPressed.Broadcast();
	for (int32 Frame = 0; Frame < 30 && Button->Hold(0.05f); ++Frame)
	{
	}
	TestEqual(TEXT("The finished hold is a click"), Recorder.Take(), FString(TEXT("Sound.Click")));
	Root->OnReleased.Broadcast();
	Root->OnClicked.Broadcast();
	TestEqual(TEXT("...and letting go adds nothing"), Recorder.Take(), Silence);
	Button->SetRequiresHold(false);

	// One action, one sound.
	const FDelegateHandle Handle = Button->OnClicked().AddLambda([Button]() { UPrismThemeLibrary::PlayThemeSound(Button, TEXT("Sound.Notify")); });
	Click(Button);
	TestEqual(TEXT("A click that plays a sound of its own has only that"), Recorder.Take(), FString(TEXT("Sound.Notify")));
	Button->OnClicked().Remove(Handle);

	// The button's choice, then the style's.
	FPrismButtonSounds Sounds;
	Sounds.Click = TEXT("Sound.Back");
	Button->SetSounds(Sounds);
	Click(Button);
	TestEqual(TEXT("A Back button's own sound"), Recorder.Take(), FString(TEXT("Sound.Back")));
	UPrismButtonStyle* Style = NewObject<UPrismButtonStyle>(GetTransientPackage());
	Style->Sounds.Click = TEXT("Sound.Notify");
	Button->SetPrismStyle(Style);
	Click(Button);
	TestEqual(TEXT("A style that does not set sounds leaves the button's"), Recorder.Take(), FString(TEXT("Sound.Back")));
	Style->bSetSounds = true;
	Click(Button);
	TestEqual(TEXT("A style that sets them wins"), Recorder.Take(), FString(TEXT("Sound.Notify")));
	Button->SetPrismStyle(nullptr);
	Sounds.Click = NAME_None;
	Button->SetSounds(Sounds);
	Click(Button);
	TestEqual(TEXT("None is silent"), Recorder.Take(), Silence);
	Button->SetSounds(FPrismButtonSounds());
	Button->SetCommonUIClickSound(FPrismThemeRegistry::GetDefaultTheme()->FindSound(TEXT("Sound.Open"))->Get());
	Click(Button);
	TestEqual(TEXT("A sound set with CommonUI is left to CommonUI"), Recorder.Take(), Silence);

	// The controls with a sound of their own.
	UPrismCheckBox* CheckBox = Make<UPrismCheckBox>(World);
	Click(CheckBox);
	TestEqual(TEXT("A check box sounds as a switch"), Recorder.Take(), FString(TEXT("Sound.Toggle")));
	CheckBox->SetIsSelected(false);
	TestEqual(TEXT("Changed by code it is silent"), Recorder.Take(), Silence);

	UPrismTabBar* Tabs = CheckBox->WidgetTree->ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	const UCommonButtonBase* First = Tabs->AddTab(INVTEXT("Video"));
	Tabs->AddTab(INVTEXT("Audio"));
	TestEqual(TEXT("Filling a tab bar is silent"), Recorder.Take(), Silence);
	Tabs->SelectNextTab();
	TestEqual(TEXT("The next tab by a key sounds as a click on it"), Recorder.Take(), FString(TEXT("Sound.Click")));
	Tabs->SelectNextTab(/*bWrap*/ false);
	TestEqual(TEXT("No tab after the last: silent"), Recorder.Take(), Silence);
	Click(First);
	TestEqual(TEXT("A clicked tab is heard once"), Recorder.Take(), FString(TEXT("Sound.Click")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismControlSoundsTest, "PrismUI.Widgets.ControlSounds", PrismTests::Flags)
bool FPrismControlSoundsTest::RunTest(const FString& Parameters)
{
	using namespace PrismSoundTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	// Opening and closing move focus, and a headless run has no local player to own it; the engine says so.
	AddExpectedError(TEXT("is not a valid local player so it can't focus on"), EAutomationExpectedErrorFlags::Contains, 0);
	LoadThemeSounds();
	PrismSounds::FScopedRecorder Recorder;
	const FString Silence;

	// Slider: steps.
	UPrismSlider* Slider = NewObject<UPrismSlider>(GetTransientPackage());
	const TSharedRef<SWidget> SliderSlate = Slider->TakeWidget();
	Slider->SetRange(0.f, 100.f);
	Slider->SetStepSize(10.f);
	Slider->SetValue(50.f);
	TestEqual(TEXT("A slider set by code is silent"), Recorder.Take(), Silence);
	Slider->GetSlateSlider()->StepBy(1);
	TestEqual(TEXT("A step of the player's ticks"), Recorder.Take(), FString(TEXT("Sound.Tick")));
	Slider->GetSlateSlider()->StepBy(1);
	TestEqual(TEXT("Another in the same frame does not"), Recorder.Take(), Silence);
	Recorder.Time += 0.06;
	Slider->GetSlateSlider()->StepBy(1);
	TestEqual(TEXT("...a twentieth of a second later it does"), Recorder.Take(), FString(TEXT("Sound.Tick")));

	// Slider without steps: a drag, 1 % a frame, with a Key Step of 5 %. A two-way binding sends every value back.
	Slider->SetStepSize(0.f);
	Slider->SetValue(0.f);
	Slider->OnValueChanged.AddDynamic(Slider, &UPrismSlider::SetValue);
	Slider->GetSlateSlider()->SetKeyStep(0.01f);
	int32 Ticks = 0;
	for (int32 Frame = 0; Frame < 20; ++Frame)
	{
		Recorder.Time += 0.1;
		Slider->GetSlateSlider()->SetKeyStep(0.01f);
		Slider->GetSlateSlider()->StepBy(1);
		Ticks += Recorder.Take().IsEmpty() ? 0 : 1;
	}
	TestEqual(TEXT("Dragged over 20 %, it ticks at every 5 %"), Ticks, 4);

	// Stepper.
	UPrismStepper* Stepper = CreateWidget<UPrismStepper>(World, UPrismStepper::StaticClass());
	Stepper->TakeWidget();
	Stepper->AddOption(INVTEXT("Low"));
	Stepper->AddOption(INVTEXT("High"));
	Stepper->SetSelectedIndex(0);
	TestEqual(TEXT("A stepper set by code is silent"), Recorder.Take(), Silence);
	Click(Stepper->GetNextButton());
	TestEqual(TEXT("A click on an arrow is one step's sound"), Recorder.Take(), FString(TEXT("Sound.Tick")));
	Stepper->SelectNext();
	TestEqual(TEXT("Nothing further: silent"), Recorder.Take(), Silence);

	// Select. A headless run opens no menu, so what the anchor reports is sent by hand.
	UPrismSelect* Select = Make<UPrismSelect>(World);
	UPrismSelectOption* Easy = Select->AddOption(INVTEXT("Easy"));
	UPrismSelectOption* Hard = Select->AddOption(INVTEXT("Hard"));
	UMenuAnchor* Anchor = nullptr;
	Select->WidgetTree->ForEachWidget([&Anchor](UWidget* Widget) { Anchor = Anchor ? Anchor : Cast<UMenuAnchor>(Widget); });
	if (!TestNotNull(TEXT("The select has a menu anchor"), Anchor))
	{
		return false;
	}
	Anchor->OnMenuOpenChanged.Broadcast(true);
	TestEqual(TEXT("The dropdown opens"), Recorder.Take(), FString(TEXT("Sound.Open")));
	Anchor->OnMenuOpenChanged.Broadcast(false);
	TestEqual(TEXT("...and closes"), Recorder.Take(), FString(TEXT("Sound.Close")));
	Select->ChooseItem(Hard);
	TestEqual(TEXT("Choosing is one sound"), Recorder.Take(), FString(TEXT("Sound.Click")));
	Select->SetSelectedItem(Easy);
	TestEqual(TEXT("Selected by code it is silent"), Recorder.Take(), Silence);
	Click(Select->GetHeader());
	TestEqual(TEXT("The header's click leaves the sound to the dropdown"), Recorder.Take(), Silence);
	UPrismSelectMenu* Menu = CreateWidget<UPrismSelectMenu>(Select, UPrismSelectMenu::StaticClass());
	Menu->Setup(Select, nullptr);
	const TSharedRef<SWidget> MenuSlate = Menu->TakeWidget();
	Menu->SetItems(Select->GetFilteredItems(), Select->GetEntryHeight(), 288.f);
	Menu->PrepareForOpen(Easy);
	Recorder.Time += 1.0;
	Recorder.Take();
	Menu->HighlightItem(Easy);
	TestEqual(TEXT("The highlight stays: silent"), Recorder.Take(), Silence);
	Menu->HighlightItem(Hard);
	TestEqual(TEXT("The highlight moves"), Recorder.Take(), FString(TEXT("Sound.Hover")));

	// Dialog.
	UPrismDialog* Dialog = MakeDialog(World);
	Dialog->ActivateWidget();
	TestEqual(TEXT("A dialog opens"), Recorder.Take(), FString(TEXT("Sound.Open")));
	Click(Dialog->GetButton(TEXT("Yes")));
	TestEqual(TEXT("An answer is the dialog closing, not a click too"), Recorder.Take(), FString(TEXT("Sound.Close")));
	Dialog = MakeDialog(World);
	Dialog->ActivateWidget();
	Recorder.Take();
	Dialog->NativeOnHandleBackAction();
	TestEqual(TEXT("Back closes it with the same sound"), Recorder.Take(), FString(TEXT("Sound.Close")));
	Dialog = MakeDialog(World);
	Dialog->ActivateWidget();
	Recorder.Take();
	Dialog->DeactivateWidget();
	TestEqual(TEXT("Covered by another screen it is silent"), Recorder.Take(), Silence);

	// Key selector.
	UPrismKeySelector* Selector = Make<UPrismKeySelector>(World);
	Selector->SetAcceptedKeys(EPrismAcceptedKeys::KeyboardAndMouse);
	Selector->StartListening();
	Recorder.Take();
	Selector->HandleCapturedKeyDown(EKeys::Gamepad_FaceButton_Top, /*bIsRepeat*/ false);
	Selector->HandleCapturedKeyDown(EKeys::Gamepad_FaceButton_Top, /*bIsRepeat*/ true);
	TestEqual(TEXT("A key of the wrong device is refused, once"), Recorder.Take(), FString(TEXT("Sound.Error")));
	for (const FKey& Direction : { EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Right, EKeys::Gamepad_LeftStick_Down })
	{
		Recorder.Time += 0.1;
		Selector->HandleCapturedKeyDown(Direction, /*bIsRepeat*/ false);
	}
	TestEqual(TEXT("A stick moved about right after is silent"), Recorder.Take(), Silence);
	Recorder.Time += 0.5;
	Selector->HandleCapturedKeyDown(EKeys::Gamepad_LeftStick_Up, /*bIsRepeat*/ false);
	TestEqual(TEXT("Later it is refused aloud again"), Recorder.Take(), FString(TEXT("Sound.Error")));
	Selector->HandleCapturedKeyDown(EKeys::K, /*bIsRepeat*/ false);
	TestEqual(TEXT("A key is chosen"), Recorder.Take(), FString(TEXT("Sound.Toggle")));
	Selector->StartListening();
	Selector->HandleCapturedKeyDown(EKeys::Escape, /*bIsRepeat*/ false);
	TestEqual(TEXT("A cancel key"), Recorder.Take(), FString(TEXT("Sound.Back")));
	Selector->StartListening();
	Selector->TickListening(60.f);
	TestEqual(TEXT("No time left"), Recorder.Take(), FString(TEXT("Sound.Back")));
	return true;
}

#endif
