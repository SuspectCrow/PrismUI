#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "CommonInputSettings.h"
#include "Components/HorizontalBox.h"
#include "Components/OverlaySlot.h"
#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "Core/PrismUIActions.h"
#include "CommonActivatableWidget.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"
#include "ICommonInputModule.h"
#include "InputAction.h"
#include "Input/CommonUIInputTypes.h"
#include "Input/UIActionBinding.h"
#include "InputTriggers.h"
#include "InputMappingContext.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismActionBar.h"
#include "Widgets/PrismDialog.h"
#include "Widgets/PrismKeyHint.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismKeyHintTestsPrivate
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

	UPrismKeyHint* MakeHint(UWorld* World)
	{
		UPrismKeyHint* Hint = CreateWidget<UPrismKeyHint>(World, UPrismKeyHint::StaticClass());
		Hint->TakeWidget();
		return Hint;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismKeyHintTest, "PrismUI.Widgets.KeyHint", PrismTests::Flags)
bool FPrismKeyHintTest::RunTest(const FString& Parameters)
{
	using namespace PrismKeyHintTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the hint in"), World))
	{
		return false;
	}
	UPrismKeyHint* Hint = MakeHint(World);
	if (!TestTrue(TEXT("The ready layout has a chip, a hold strip and a text"), Hint->GetBackground() && Hint->GetHoldFill() && Hint->GetKeyTextWidget()))
	{
		return false;
	}

	// One key: its name, whatever device is in use.
	Hint->SetKey(EKeys::Escape);
	TestEqual(TEXT("A key shows"), Hint->GetDisplayedKey(), EKeys::Escape);
	TestEqual(TEXT("...under its glyph name"), Hint->GetKeyText().ToString(), FString(TEXT("Esc")));
	TestEqual(TEXT("...on a visible chip"), Hint->WidgetTree->RootWidget->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);

	// An action without a player (the designer): no mappings to ask, so the chip names the action.
	UInputAction* Action = NewObject<UInputAction>(GetTransientPackage(), TEXT("IA_TestHintBack"));
	Action->ActionDescription = FText::FromString(TEXT("Back"));
	Hint->SetInputAction(Action);
	TestFalse(TEXT("An action without a player has no key"), Hint->GetDisplayedKey().IsValid());
	TestEqual(TEXT("...and shows its description"), Hint->GetKeyText().ToString(), FString(TEXT("Back")));
	TestEqual(TEXT("...at full opacity outside the designer"), Hint->GetKeyTextWidget()->GetRenderOpacity(), 1.f);
#if WITH_EDITOR
	// In the designer the name is marked as a stand-in for the key: in brackets and faded.
	// (Designer flags only add up, so a hint of its own.)
	UPrismKeyHint* DesignerHint = MakeHint(World);
	DesignerHint->SetDesignerFlags(EWidgetDesignFlags::Designing);
	DesignerHint->SetInputAction(Action);
	TestEqual(TEXT("The designer shows the name in brackets"), DesignerHint->GetKeyText().ToString(), FString(TEXT("[Back]")));
	TestTrue(TEXT("...faded"), DesignerHint->GetKeyTextWidget()->GetRenderOpacity() < 1.f);
#endif
	Hint->SetInputAction(nullptr);
	TestEqual(TEXT("No action hides the chip"), Hint->WidgetTree->RootWidget->GetVisibility(), ESlateVisibility::Collapsed);
	Hint->SetKey(EKeys::Enter);

	// The hold strip fills from the left as far as the hold has come.
	TestEqual(TEXT("No hold: the strip is hidden"), Hint->GetHoldFill()->GetVisibility(), ESlateVisibility::Collapsed);
	Hint->SetHoldProgress(0.4f);
	TestTrue(TEXT("A hold shows the strip"), Hint->GetHoldFill()->GetVisibility() == ESlateVisibility::HitTestInvisible
		&& FMath::IsNearlyEqual(Hint->GetHoldFill()->GetRenderTransform().Scale.X, 0.4f));
	TestEqual(TEXT("...growing from the left edge"), Hint->GetHoldFill()->GetRenderTransformPivot(), FVector2D(0.f, 0.5f));
	Hint->SetHoldProgress(2.f);
	TestEqual(TEXT("Progress stops at full"), Hint->GetHoldProgress(), 1.f);
	Hint->SetHoldProgress(0.f);
	TestEqual(TEXT("Back to none hides it"), Hint->GetHoldFill()->GetVisibility(), ESlateVisibility::Collapsed);

	// The look: a key cap from the theme, a minimum size, the text's style; then a Look and a Style.
	const FPrismKeyHintLook Default;
	TestEqual(TEXT("The chip is the theme's surface"), Hint->GetBackground()->GetAppearance().Fills[0].Color.Token, FName(TEXT("Surface")));
	TestTrue(TEXT("...at least 24 by 24"), Hint->GetBackground()->GetSizeConstraints().bOverrideMinWidth && FMath::IsNearlyEqual(Hint->GetBackground()->GetSizeConstraints().MinWidth, 24.f)
		&& FMath::IsNearlyEqual(Hint->GetBackground()->GetSizeConstraints().MinHeight, 24.f));
	TestEqual(TEXT("The text is a small label"), Hint->GetKeyTextWidget()->GetTypography(), Default.Typography);
	FPrismKeyHintLook Own;
	Own.Typography = TEXT("Label.Large");
	Own.Padding = FMargin(10.f, 4.f);
	Hint->SetLook(Own);
	TestEqual(TEXT("Set Look styles the text"), Hint->GetKeyTextWidget()->GetTypography(), FName(TEXT("Label.Large")));
	TestEqual(TEXT("...and pads it"), Cast<UOverlaySlot>(Hint->GetKeyTextWidget()->Slot)->GetPadding(), FMargin(10.f, 4.f));
	UPrismKeyHintStyle* Style = NewObject<UPrismKeyHintStyle>(GetTransientPackage());
	Style->Look.MinSize = FVector2D(40.f, 0.f);
	Hint->SetStyle(Style);
	TestTrue(TEXT("A style asset takes over"), FMath::IsNearlyEqual(Hint->GetBackground()->GetSizeConstraints().MinWidth, 40.f)
		&& !Hint->GetBackground()->GetSizeConstraints().bOverrideMinHeight);
	Hint->SynchronizeProperties();
	TestTrue(TEXT("...and survives a sync"), FMath::IsNearlyEqual(Hint->GetBackground()->GetSizeConstraints().MinWidth, 40.f));
	static_cast<UWidget*>(Hint)->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismActionBarTest, "PrismUI.Widgets.ActionBar", PrismTests::Flags)
bool FPrismActionBarTest::RunTest(const FString& Parameters)
{
	using namespace PrismKeyHintTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}

	// The bar makes Prism Action Buttons without a Blueprint telling it to.
	const FClassProperty* EntryClass = FindFProperty<FClassProperty>(UCommonBoundActionBar::StaticClass(), TEXT("ActionButtonClass"));
	if (!TestNotNull(TEXT("The engine's entry class setting is there"), EntryClass))
	{
		return false;
	}
	TestEqual(TEXT("A Prism Action Bar's entries are Prism Action Buttons"),
		EntryClass->GetObjectPropertyValue_InContainer(GetDefault<UPrismActionBar>()), static_cast<UObject*>(UPrismActionButton::StaticClass()));

	// An entry: the key chip, then the name.
	UPrismActionButton* Button = CreateWidget<UPrismActionButton>(World, UPrismActionButton::StaticClass());
	Button->TakeWidget();
	UPrismKeyHint* KeyHint = Button->GetKeyHint();
	TestTrue(TEXT("An entry has a key chip and a name"), KeyHint && Button->GetLabel());
	const UHorizontalBox* Row = KeyHint ? Cast<UHorizontalBox>(KeyHint->GetParent()) : nullptr;
	TestTrue(TEXT("...the chip first"), Row && Row->GetChildIndex(KeyHint) == 0 && Row->GetChildIndex(Button->GetLabel()) == 1);
	Button->SetRepresentedAction(FUIActionBindingHandle());
	TestTrue(TEXT("An unknown action leaves an empty entry"), Button->GetLabelText().IsEmpty() && KeyHint && KeyHint->GetInputAction() == nullptr);

	// A held action, bound the way CommonUI binds a screen's actions: the entry takes its name and key, and its
	// chip fills as CommonUI reports the hold.
	UInputAction* Delete = NewObject<UInputAction>(GetTransientPackage(), TEXT("IA_TestHoldDelete"));
	Delete->ActionDescription = FText::FromString(TEXT("Delete"));
	UInputTriggerHold* Hold = NewObject<UInputTriggerHold>(Delete);
	Hold->HoldTimeThreshold = 1.f;
	Delete->Triggers.Add(Hold);
	int32 Executed = 0;
	FBindUIActionArgs Args(Delete, /*bShouldDisplayInActionBar*/ true, FSimpleDelegate::CreateLambda([&Executed]() { ++Executed; }));
	FUIActionBindingHandle Handle = FUIActionBinding::TryCreate(*Button, Args, /*UserIndex*/ 0);
	const TSharedPtr<FUIActionBinding> Binding = FUIActionBinding::FindBinding(Handle);
	if (TestTrue(TEXT("CommonUI makes the binding"), Binding.IsValid() && KeyHint))
	{
		Button->SetRepresentedAction(Handle);
		TestEqual(TEXT("The entry is named after the action"), Button->GetLabelText().ToString(), FString(TEXT("Delete")));
		TestEqual(TEXT("...and its chip follows the action"), KeyHint->GetInputAction(), Delete);
		Binding->OnHoldActionProgressed.Broadcast(0.5f);
		TestTrue(TEXT("Half a hold fills half the chip"), FMath::IsNearlyEqual(KeyHint->GetHoldProgress(), 0.5f)
			&& KeyHint->GetHoldFill()->GetVisibility() == ESlateVisibility::HitTestInvisible);
		Binding->OnHoldActionProgressed.Broadcast(0.f);
		TestEqual(TEXT("A release or a finished hold empties it"), KeyHint->GetHoldFill()->GetVisibility(), ESlateVisibility::Collapsed);

		// Another action in the same entry: the old binding no longer moves the chip.
		Button->SetRepresentedAction(FUIActionBindingHandle());
		Binding->OnHoldActionProgressed.Broadcast(0.7f);
		TestEqual(TEXT("A new action stops following the old hold"), KeyHint->GetHoldProgress(), 0.f);
		Button->SetRepresentedAction(Handle);
		static_cast<UWidget*>(Button)->ReleaseSlateResources(true);
		Binding->OnHoldActionProgressed.Broadcast(0.7f);
		TestEqual(TEXT("...and neither does a released entry"), KeyHint->GetHoldProgress(), 0.f);
		TestEqual(TEXT("Showing a hold never runs the action"), Executed, 0);
	}
	Handle.Unregister();
	static_cast<UWidget*>(Button)->ReleaseSlateResources(true);

	// A project with a UI Mapping Context: CommonUI's Back and Click are Enhanced Input actions, and Prism adds their keys.
	// A project without one has no such setup to check.
	if (!GetDefault<UPrismUISettings>()->UIMappingContext.IsNull())
	{
		ICommonInputModule::GetSettings().LoadData();
		const UInputAction* Back = ICommonInputModule::GetSettings().GetEnhancedInputBackAction();
		TestNotNull(TEXT("CommonUI has a Back action"), Back);
		TestNotNull(TEXT("CommonUI has a Click action"), ICommonInputModule::GetSettings().GetEnhancedInputClickAction());
		const UInputMappingContext* Context = GetDefault<UPrismUISettings>()->UIMappingContext.LoadSynchronous();
		if (TestNotNull(TEXT("Prism's UI Mapping Context loads"), Context))
		{
			bool bEscapeIsBack = false;
			bool bRightFaceIsBack = false;
			for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
			{
				bEscapeIsBack |= Mapping.Action == Back && Mapping.Key == EKeys::Escape;
				bRightFaceIsBack |= Mapping.Action == Back && Mapping.Key == EKeys::Gamepad_FaceButton_Right;
			}
			TestTrue(TEXT("...and maps Back to Escape and the right face button"), bEscapeIsBack && bRightFaceIsBack);
		}

		// CommonUI only finds Hold triggers on Enhanced Input actions with this on (Config/DefaultEngine.ini).
		const IConsoleVariable* HoldKeys = IConsoleManager::Get().FindConsoleVariable(TEXT("CommonUI.bEnhancedInputDynamicallyResolveHoldKeysForInputAction"));
		TestTrue(TEXT("Held UI actions are on"), HoldKeys && HoldKeys->GetBool());
		// Without it, CommonUI runs a held action on a quick tap of its key.
		const IConsoleVariable* WaitForHold = IConsoleManager::Get().FindConsoleVariable(TEXT("CommonUI.AlwaysWaitForHoldActionToComplete"));
		TestTrue(TEXT("...and run only when the hold completes"), WaitForHold && WaitForHold->GetBool());
	}

	// A dialog shows its Back in an action bar only when Back chooses something, under that button's label.
	UPrismDialog* Dialog = CreateWidget<UPrismDialog>(World, UPrismDialog::StaticClass());
	FPrismDialogButton Keep;
	Keep.Id = TEXT("Keep");
	Keep.Label = FText::FromString(TEXT("Keep"));
	FPrismDialogButton Cancel;
	Cancel.Id = TEXT("Cancel");
	Cancel.Label = FText::FromString(TEXT("Never mind"));
	Cancel.bCancel = true;
	const FBoolProperty* Displayed = FindFProperty<FBoolProperty>(UCommonActivatableWidget::StaticClass(), TEXT("bIsBackActionDisplayedInActionBar"));
	const FTextProperty* DisplayName = FindFProperty<FTextProperty>(UCommonActivatableWidget::StaticClass(), TEXT("OverrideBackActionDisplayName"));
	if (TestTrue(TEXT("The engine's Back display settings are there"), Displayed && DisplayName))
	{
		Dialog->SetContent(FText::GetEmpty(), FText::GetEmpty(), { Keep, Cancel });
		TestTrue(TEXT("With a Cancel button, Back shows"), Displayed->GetPropertyValue_InContainer(Dialog));
		TestEqual(TEXT("...named after it"), DisplayName->GetPropertyValue_InContainer(Dialog).ToString(), FString(TEXT("Never mind")));
		Dialog->SetContent(FText::GetEmpty(), FText::GetEmpty(), { Keep });
		TestFalse(TEXT("Without one, Back does not show"), Displayed->GetPropertyValue_InContainer(Dialog));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismKeyGlyphsTest, "PrismUI.Widgets.KeyGlyphs", PrismTests::Flags)
bool FPrismKeyGlyphsTest::RunTest(const FString& Parameters)
{
	const UPrismKeyGlyphs& Glyphs = *GetDefault<UPrismKeyGlyphs>();
	const auto Text = [&Glyphs](const FKey& Key, const TCHAR* Gamepad) { return Glyphs.GetKeyText(Key, Gamepad).ToString(); };

	TestEqual(TEXT("Keyboard keys have short names"), Text(EKeys::Escape, TEXT("")), FString(TEXT("Esc")));
	TestEqual(TEXT("...the mouse too"), Text(EKeys::LeftMouseButton, TEXT("")), FString(TEXT("LMB")));
	TestEqual(TEXT("Any gamepad: the bottom face button is A"), Text(EKeys::Gamepad_FaceButton_Bottom, TEXT("Generic")), FString(TEXT("A")));
	TestEqual(TEXT("...and the right one B"), Text(EKeys::Gamepad_FaceButton_Right, TEXT("")), FString(TEXT("B")));
	TestEqual(TEXT("A PlayStation pad names it by shape"), Text(EKeys::Gamepad_FaceButton_Bottom, TEXT("PS5")), FString(TEXT("\u2715")));
	TestEqual(TEXT("...its shoulders L1 and R1"), Text(EKeys::Gamepad_RightShoulder, TEXT("DualSense")), FString(TEXT("R1")));
	TestEqual(TEXT("A key the family does not rename falls back to the gamepad list"), Text(EKeys::Gamepad_DPad_Up, TEXT("PS5")), FString(TEXT("D-pad Up")));
	TestEqual(TEXT("A key in no list shows the engine's short name"), Text(EKeys::F5, TEXT("")), EKeys::F5.GetDisplayName(false).ToString());
	TestTrue(TEXT("No key, no text"), Glyphs.GetKeyText(FKey(), NAME_None).IsEmpty());

	// A game's own asset: an empty label falls back, a family is found by any of its names.
	UPrismKeyGlyphs* Own = NewObject<UPrismKeyGlyphs>(GetTransientPackage());
	Own->Gamepad.Add(EKeys::Gamepad_FaceButton_Bottom, FPrismKeyGlyph(FText::GetEmpty()));
	FPrismGamepadGlyphs& Switch = Own->GamepadFamilies.AddDefaulted_GetRef();
	Switch.GamepadNames = { TEXT("Switch") };
	Switch.Keys.Add(EKeys::Gamepad_FaceButton_Right, FPrismKeyGlyph(FText::FromString(TEXT("A"))));
	TestEqual(TEXT("An empty label shows the engine's name"), Own->GetKeyText(EKeys::Gamepad_FaceButton_Bottom, NAME_None).ToString(),
		EKeys::Gamepad_FaceButton_Bottom.GetDisplayName(false).ToString());
	TestEqual(TEXT("A family of the game's own is used for its pads"), Own->GetKeyText(EKeys::Gamepad_FaceButton_Right, TEXT("Switch")).ToString(), FString(TEXT("A")));
	const TGuardValue<TSoftObjectPtr<UPrismKeyGlyphs>> NoAsset(GetMutableDefault<UPrismUISettings>()->KeyGlyphs, nullptr);
	TestTrue(TEXT("Without a Key Glyphs asset in the settings, the defaults are used"), &UPrismKeyGlyphs::Get() == GetDefault<UPrismKeyGlyphs>());

	// A theme can name the keys its own way, and a child theme takes its parent's names.
	Own->KeyboardAndMouse.Add(EKeys::LeftControl, FPrismKeyGlyph(INVTEXT("CTRL")));
	Own->KeyboardAndMouse.Add(EKeys::F, FPrismKeyGlyph(INVTEXT("[F]")));
	UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage());
	Theme->Parent = UPrismTheme::GetBuiltInTheme();
	UPrismTheme* ChildTheme = NewObject<UPrismTheme>(GetTransientPackage());
	ChildTheme->Parent = Theme;
	TestTrue(TEXT("A theme without Key Glyphs uses the project's"), &UPrismKeyGlyphs::Get(ChildTheme) == GetDefault<UPrismKeyGlyphs>());
	Theme->KeyGlyphs = Own;
	TestTrue(TEXT("With them, its own"), &UPrismKeyGlyphs::Get(Theme) == Own && &UPrismKeyGlyphs::Get(ChildTheme) == Own);

	UWorld* World = PrismKeyHintTestsPrivate::FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the hint in"), World))
	{
		return false;
	}
	// A combo: a chip per key.
	UPrismCheckBox* Host = CreateWidget<UPrismCheckBox>(World, UPrismCheckBox::StaticClass());
	UPrismKeyHint* Hint = Host->WidgetTree->ConstructWidget<UPrismKeyHint>(UPrismKeyHint::StaticClass());
	const TSharedRef<SWidget> Slate = Hint->TakeWidget();
	const auto ReadChips = [Hint]()
	{
		FString Result;
		for (UWidget* Each : Hint->GetModifiers()->GetAllChildren())
		{
			const UPanelWidget* Chip = Cast<UPanelWidget>(Each);
			const UPrismText* Text = Cast<UPrismText>(Chip ? Chip->GetChildAt(3) : Each);
			Result += Text->GetText().ToString() + TEXT("|");
		}
		return Result + Hint->GetKeyTextWidget()->GetText().ToString();
	};
	TestEqual(TEXT("One key: no other chips"), Hint->GetModifiers()->GetChildrenCount(), 0);
	Hint->SetCombo(FInputChord(EKeys::F, EModifierKey::Control | EModifierKey::Shift));
	TestEqualSensitive(TEXT("A combo has a chip per key, with the separator between"), *ReadChips(), TEXT("Ctrl|+|Shift|+|F"));
	TestTrue(TEXT("...and one text for code"), Hint->GetKeyText().ToString() == TEXT("Ctrl + Shift + F") && Hint->GetDisplayedKey() == EKeys::F);
	FPrismKeyHintLook NoSeparator;
	NoSeparator.ChipSeparator = FText::GetEmpty();
	Hint->SetLook(NoSeparator);
	TestEqualSensitive(TEXT("Without a separator, only the chips"), *ReadChips(), TEXT("Ctrl|Shift|F"));
	Host->SetThemeOverride(ChildTheme);
	Hint->SetCombo(FInputChord(EKeys::F, EModifierKey::Control));
	TestEqualSensitive(TEXT("In a theme with names of its own, those"), *ReadChips(), TEXT("CTRL|[F]"));
	Host->SetThemeOverride(nullptr);
	Hint->HandleThemeChanged();
	TestEqualSensitive(TEXT("...and the project's again when the theme goes"), *ReadChips(), TEXT("Ctrl|F"));
	Slate->SlatePrepass(1.f);
	const FVector2D ComboSize = Slate->GetDesiredSize();
	Hint->SetKey(EKeys::Escape);
	TestEqualSensitive(TEXT("Back to one key"), *ReadChips(), TEXT("Esc"));
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("A combo is as high as one key, and wider"), FMath::IsNearlyEqual(ComboSize.Y, Slate->GetDesiredSize().Y, 0.01) && ComboSize.X > Slate->GetDesiredSize().X);
	Hint->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismUIActionsTest, "PrismUI.Widgets.UIActions", PrismTests::Flags)
bool FPrismUIActionsTest::RunTest(const FString& Parameters)
{
	using namespace PrismKeyHintTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the screen in"), World))
	{
		return false;
	}
	// Each refusal says why in the log.
	AddExpectedMessage(TEXT("RegisterPrismUIAction"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 3);

	UCommonActivatableWidget* Screen = CreateWidget<UCommonActivatableWidget>(World, UCommonActivatableWidget::StaticClass());
	UInputAction* Action = NewObject<UInputAction>(GetTransientPackage(), TEXT("IA_TestDelete"));
	const FPrismUIActionEvent NoEvent;
	TestFalse(TEXT("No widget: nothing is registered"), UPrismUIActions::RegisterPrismUIAction(nullptr, Action, FText::GetEmpty(), true, NoEvent).IsValid());
	TestFalse(TEXT("No action: nothing is registered"), UPrismUIActions::RegisterPrismUIAction(Screen, nullptr, FText::GetEmpty(), true, NoEvent).IsValid());
	// A screen without a local player has no CommonUI router to route its input.
	const FUIActionBindingHandle Handle = UPrismUIActions::RegisterPrismUIAction(Screen, Action, FText::FromString(TEXT("Delete")), true, NoEvent);
	TestFalse(TEXT("No player: nothing is registered"), UPrismUIActions::IsPrismUIActionRegistered(Handle));
	UPrismUIActions::UnregisterPrismUIAction(Screen, Handle);
	return true;
}

#endif
