#include "Blueprint/UserWidget.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/App.h"
#include "Styles/PrismStepperStyle.h"
#include "Tests/PrismStepperTestListener.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismStateShape.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismStepperParts.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismStepperTestsPrivate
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

	/** Sets a protected property the designer edits, as the designer would. */
	template <typename PropertyType, typename ValueType>
	void SetProperty(UPrismStepper* Stepper, FName Name, const ValueType& Value)
	{
		if (PropertyType* Property = FindFProperty<PropertyType>(UPrismStepper::StaticClass(), Name))
		{
			*Property->template ContainerPtrToValuePtr<ValueType>(Stepper) = Value;
		}
	}

	UPrismStepper* MakeStepper(const TArray<FText>& Options)
	{
		UWorld* World = FindAnyWorld();
		UPrismStepper* Stepper = World ? CreateWidget<UPrismStepper>(World, UPrismStepper::StaticClass()) : nullptr;
		if (Stepper)
		{
			SetProperty<FArrayProperty>(Stepper, TEXT("DefaultOptions"), Options);
		}
		return Stepper;
	}

	TArray<FText> MakeLabels()
	{
		return { INVTEXT("Low"), INVTEXT("Medium"), INVTEXT("High") };
	}

	/** Whether an arrow takes clicks. A faded one does not. */
	bool IsUsable(const UPrismButtonBase* Arrow)
	{
		return Arrow && Arrow->IsInteractionEnabled() && !EnumHasAnyFlags(Arrow->GetStateFlags(), EPrismWidgetState::Disabled);
	}

	bool IsFaded(const UPrismButtonBase* Arrow)
	{
		return Arrow && !Arrow->IsInteractionEnabled() && EnumHasAnyFlags(Arrow->GetStateFlags(), EPrismWidgetState::Disabled);
	}

	/** The widget inside another that takes focus: CommonUI's button, to which the stepper passes its focus on. */
	TSharedPtr<SWidget> FindFocusableInside(const TSharedRef<SWidget>& Widget)
	{
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Children && Index < Children->Num(); ++Index)
		{
			const TSharedRef<SWidget> Child = Children->GetChildAt(Index);
			const TSharedPtr<SWidget> Found = Child->SupportsKeyboardFocus() ? Child.ToSharedPtr() : FindFocusableInside(Child);
			if (Found)
			{
				return Found;
			}
		}
		return nullptr;
	}

	/**
	 * Hands input to a stepper in the order Slate does when it has focus: keys on their way down, the stick to the
	 * focused button first and then up. (Real focus needs a window on screen.)
	 */
	struct FFocusedStepper
	{
		TSharedRef<SWidget> Outer;
		TSharedPtr<SWidget> Focused;

		explicit FFocusedStepper(UPrismStepper& Stepper) : Outer(Stepper.TakeWidget()), Focused(FindFocusableInside(Outer)) {}

		/** Whether the stepper took the key. */
		bool KeyDown(const FKey& Key, bool bRepeat = false)
		{
			return Outer->OnPreviewKeyDown(FGeometry(), FKeyEvent(Key, FModifierKeysState(), 0, bRepeat, 0, 0)).IsEventHandled();
		}

		void Stick(float Value)
		{
			const FAnalogInputEvent Event(EKeys::Gamepad_LeftX, FModifierKeysState(), 0, false, 0, 0, Value);
			const FReply Reply = Focused->OnAnalogValueChanged(FGeometry(), Event);
			if (!Reply.IsEventHandled())
			{
				Outer->OnAnalogValueChanged(FGeometry(), Event);
			}
			else if (Reply.GetNavigationType() != EUINavigation::Invalid)
			{
				Navigate(Reply.GetNavigationType());
			}
		}

		/** Whether the stepper keeps focus: a custom answer that names no widget. */
		bool Navigate(EUINavigation Direction)
		{
			const FNavigationReply Reply = Outer->OnNavigation(FGeometry(), FNavigationEvent(FModifierKeysState(), 0, Direction, ENavigationGenesis::Controller));
			return Reply.GetBoundaryRule() == EUINavigationRule::Custom && !Reply.GetFocusDelegate().Execute(Direction).IsValid();
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStepperTest, "PrismUI.Widgets.Stepper", PrismTests::Flags)
bool FPrismStepperTest::RunTest(const FString& Parameters)
{
	using namespace PrismStepperTestsPrivate;

	UPrismStepper* Stepper = MakeStepper(MakeLabels());
	if (!TestNotNull(TEXT("The stepper is created without a Blueprint"), Stepper))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Stepper->TakeWidget();
	if (!TestTrue(TEXT("It built every part"), Stepper->GetBackground() && Stepper->GetPreviousButton() && Stepper->GetNextButton() && Stepper->GetValueText() && Stepper->GetPips()))
	{
		return false;
	}
	UPrismStepperTestListener* Listener = NewObject<UPrismStepperTestListener>(GetTransientPackage());
	Stepper->OnSelectionChanged.AddDynamic(Listener, &UPrismStepperTestListener::HandleSelectionChanged);

	// Three options, the first one selected.
	TestTrue(TEXT("It starts with the first default option"), Stepper->GetItemCount() == 3 && Stepper->GetSelectedIndex() == 0);
	TestEqual(TEXT("...and shows it"), Stepper->GetValueText()->GetText().ToString(), FString(TEXT("Low")));
	TestTrue(TEXT("Its left arrow is faded, its right one is not"), IsFaded(Stepper->GetPreviousButton()) && IsUsable(Stepper->GetNextButton()));
	TestTrue(TEXT("One dot per option, the first one lit"), Stepper->GetPips()->GetCount() == 3 && Stepper->GetPips()->GetSelected() == 0);
	TestTrue(TEXT("The arrows take no focus"), !Stepper->GetPreviousButton()->GetIsFocusable() && !Stepper->GetNextButton()->GetIsFocusable() && Stepper->GetIsFocusable());
	const UPrismStepperArrow* Previous = Cast<UPrismStepperArrow>(Stepper->GetPreviousButton());
	const UPrismStepperArrow* Next = Cast<UPrismStepperArrow>(Stepper->GetNextButton());
	TestTrue(TEXT("One arrow points left, the other right"), Previous && Next && !Previous->PointsRight() && Next->PointsRight());

	TestFalse(TEXT("There is nothing before the first option"), Stepper->SelectPrevious());
	TestTrue(TEXT("...and nothing is reported"), Listener->Take().IsEmpty());
	TestTrue(TEXT("A step to the right"), Stepper->SelectNext() && Stepper->GetSelectedIndex() == 1);
	TestTrue(TEXT("...is reported once, with its option"), Listener->Take() == TArray<int32>{ 1 } && Listener->LastItem == Stepper->GetItemAt(1));
	TestTrue(TEXT("Both arrows can be used in the middle"), IsUsable(Stepper->GetPreviousButton()) && IsUsable(Stepper->GetNextButton()));
	Stepper->SetSelectedIndex(1);
	TestTrue(TEXT("The same option again is not reported"), Listener->Take().IsEmpty());

	// The arrows, as a click ends.
	Stepper->GetNextButton()->OnClicked().Broadcast();
	TestTrue(TEXT("The right arrow steps to the last option"), Stepper->GetSelectedIndex() == 2 && Stepper->GetValueText()->GetText().ToString() == TEXT("High"));
	TestTrue(TEXT("...where it fades"), IsUsable(Stepper->GetPreviousButton()) && IsFaded(Stepper->GetNextButton()) && Stepper->GetPips()->GetSelected() == 2);
	Stepper->GetNextButton()->OnClicked().Broadcast();
	TestEqual(TEXT("Nothing after the last option"), Stepper->GetSelectedIndex(), 2);

	// Wrap Around.
	Stepper->SetWrapAround(true);
	TestTrue(TEXT("With Wrap Around no arrow is faded"), IsUsable(Stepper->GetPreviousButton()) && IsUsable(Stepper->GetNextButton()));
	Stepper->GetNextButton()->OnClicked().Broadcast();
	TestEqual(TEXT("...and the first option follows the last"), Stepper->GetSelectedIndex(), 0);
	Stepper->GetPreviousButton()->OnClicked().Broadcast();
	TestEqual(TEXT("...and the other way round"), Stepper->GetSelectedIndex(), 2);
	Stepper->SetWrapAround(false);
	TestTrue(TEXT("Without it the last option's arrow fades again"), IsFaded(Stepper->GetNextButton()));

	// Loading and disabled take no steps from the player; code still can.
	Stepper->SetIsLoading(true);
	Stepper->GetPreviousButton()->OnClicked().Broadcast();
	TestEqual(TEXT("No step while loading"), Stepper->GetSelectedIndex(), 2);
	Stepper->SetIsLoading(false);
	Stepper->SetIsEnabled(false);
	TestTrue(TEXT("Both arrows of a disabled stepper are faded"), IsFaded(Stepper->GetPreviousButton()) && IsFaded(Stepper->GetNextButton()));
	TestTrue(TEXT("...and its dots"), Stepper->GetPips()->GetRenderOpacity() < 1.f);
	Stepper->SetSelectedIndex(0);
	TestEqual(TEXT("Code can change a disabled stepper"), Stepper->GetSelectedIndex(), 0);
	Stepper->SetIsEnabled(true);
	TestTrue(TEXT("Enabled again, the arrows follow the selection"), IsFaded(Stepper->GetPreviousButton()) && IsUsable(Stepper->GetNextButton()));
	TestEqual(TEXT("...and the dots are back"), Stepper->GetPips()->GetRenderOpacity(), 1.f);

	Stepper->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStepperOptionsTest, "PrismUI.Widgets.StepperOptions", PrismTests::Flags)
bool FPrismStepperOptionsTest::RunTest(const FString& Parameters)
{
	using namespace PrismStepperTestsPrivate;

	UPrismStepper* Stepper = MakeStepper({});
	if (!TestNotNull(TEXT("A stepper"), Stepper))
	{
		return false;
	}
	SetProperty<FTextProperty>(Stepper, TEXT("Placeholder"), INVTEXT("Custom"));
	const TSharedRef<SWidget> Slate = Stepper->TakeWidget();
	TestTrue(TEXT("Without options both arrows are faded"), IsFaded(Stepper->GetPreviousButton()) && IsFaded(Stepper->GetNextButton()));
	TestFalse(TEXT("...and there is no step"), Stepper->SelectNext() || Stepper->SelectPrevious());

	UPrismSelectOption* Low = Stepper->AddOption(INVTEXT("Low"), TEXT("Low"));
	UPrismSelectOption* Medium = Stepper->AddOption(INVTEXT("Medium"), TEXT("Medium"));
	UPrismSelectOption* High = Stepper->AddOption(INVTEXT("High"), TEXT("High"));
	TestTrue(TEXT("Added options select nothing"), Stepper->GetItemCount() == 3 && Stepper->GetSelectedIndex() == INDEX_NONE);
	TestTrue(TEXT("Options are found by value"), Stepper->FindOption(TEXT("Medium")) == Medium && !Stepper->FindOption(TEXT("Epic")));
	TestEqual(TEXT("With nothing selected the placeholder shows"), Stepper->GetValueText()->GetText().ToString(), FString(TEXT("Custom")));
	TestTrue(TEXT("...and no dot is lit"), Stepper->GetPips()->GetCount() == 3 && Stepper->GetPips()->GetSelected() == INDEX_NONE);
	TestTrue(TEXT("...and both arrows can be used"), IsUsable(Stepper->GetPreviousButton()) && IsUsable(Stepper->GetNextButton()));
	Stepper->SelectPrevious();
	TestTrue(TEXT("From nothing, left enters at the last option"), Stepper->GetSelectedItem() == High);
	Stepper->SetSelectedIndex(INDEX_NONE);
	Stepper->SelectNext();
	TestTrue(TEXT("...and right at the first"), Stepper->GetSelectedItem() == Low);

	UPrismStepperTestListener* Listener = NewObject<UPrismStepperTestListener>(GetTransientPackage());
	Stepper->OnSelectionChanged.AddDynamic(Listener, &UPrismStepperTestListener::HandleSelectionChanged);
	Stepper->SetSelectedItem(High);
	Listener->Take();
	Stepper->RemoveItem(Low);
	TestTrue(TEXT("An option before the selected one goes: the same one stays selected"), Stepper->GetSelectedItem() == High && Stepper->GetSelectedIndex() == 1);
	TestTrue(TEXT("...which is no new selection"), Listener->Take().IsEmpty());
	Stepper->SetItems({ Medium, Low, nullptr, Low });
	TestTrue(TEXT("A new list keeps each option once"), Stepper->GetItemCount() == 2);
	TestTrue(TEXT("The selected option is not in it: nothing is selected, reported once"), Stepper->GetSelectedIndex() == INDEX_NONE && Listener->Take() == TArray<int32>{ INDEX_NONE } && !Listener->LastItem);

	AddExpectedMessage(TEXT("SetSelectedItem .* Result=NotAnItem"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);
	Stepper->SetSelectedItem(High);
	TestEqual(TEXT("Something that is not an option is not selected"), Stepper->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));

	// An option of the game's own shows its name; one option alone has nothing to step to.
	UPrismStepperTestListener* Object = NewObject<UPrismStepperTestListener>(GetTransientPackage(), TEXT("PrismStepperOwnOption"));
	Stepper->SetItems({ Object });
	Stepper->SetSelectedIndex(0);
	TestEqual(TEXT("Any object can be an option"), Stepper->GetValueText()->GetText().ToString(), FString(TEXT("PrismStepperOwnOption")));
	Stepper->SetWrapAround(true);
	TestTrue(TEXT("One option alone fades both arrows, Wrap Around or not"), IsFaded(Stepper->GetPreviousButton()) && IsFaded(Stepper->GetNextButton()));
	Stepper->ReleaseSlateResources(true);

	// What code sets before the stepper is on screen is not lost to the defaults.
	UPrismStepper* Early = MakeStepper(MakeLabels());
	Early->AddOption(INVTEXT("Epic"), TEXT("Epic"));
	Early->SetSelectedIndex(0);
	const TSharedRef<SWidget> EarlySlate = Early->TakeWidget();
	TestTrue(TEXT("An option selected before the stepper is on screen stays selected"), Early->GetItemCount() == 4 && Early->GetDisplayText().ToString() == TEXT("Epic"));
	Early->ReleaseSlateResources(true);

	UPrismStepper* Mixed = MakeStepper(MakeLabels());
	Mixed->AddOption(INVTEXT("Epic"), TEXT("Epic"));
	const TSharedRef<SWidget> MixedSlate = Mixed->TakeWidget();
	TestEqual(TEXT("The default index counts the default options only"), Mixed->GetDisplayText().ToString(), FString(TEXT("Low")));
	Mixed->ReleaseSlateResources(true);

	UPrismStepper* Second = MakeStepper(MakeLabels());
	SetProperty<FIntProperty>(Second, TEXT("DefaultSelectedIndex"), 2);
	const TSharedRef<SWidget> SecondSlate = Second->TakeWidget();
	TestEqual(TEXT("Default Selected Index picks the option to start with"), Second->GetDisplayText().ToString(), FString(TEXT("High")));
	Second->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStepperLookTest, "PrismUI.Widgets.StepperLook", PrismTests::Flags)
bool FPrismStepperLookTest::RunTest(const FString& Parameters)
{
	using namespace PrismStepperTestsPrivate;

	UPrismStepper* Stepper = MakeStepper({ INVTEXT("On"), INVTEXT("A much longer option") });
	if (!TestNotNull(TEXT("A stepper"), Stepper))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Stepper->TakeWidget();
	Slate->SlatePrepass(1.f);
	const FVector2D Narrow = Slate->GetDesiredSize();
	Stepper->SelectNext();
	Slate->SlatePrepass(1.f);
	TestTrue(FString::Printf(TEXT("The stepper is as wide for a short value as for the widest one (%.0f, %.0f)"), Narrow.X, Slate->GetDesiredSize().X), Narrow.X == Slate->GetDesiredSize().X);
	TestEqual(TEXT("It is as tall as a select"), static_cast<float>(Narrow.Y), 40.f);

	UPrismStepperStyle* Style = NewObject<UPrismStepperStyle>(GetTransientPackage());
	Style->Look.ArrowSize = 48.f;
	Style->Look.PipSize = 6.f;
	Style->Look.PipSpacing = 10.f;
	Style->Look.Field.Normal.Shape.Fills.Reset();
	Stepper->SetPrismStyle(Style);
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("A style asset designs the field"), Stepper->GetBackground()->GetEffectiveLook().Normal.Shape.Fills.IsEmpty());
	TestTrue(TEXT("...the arrows"), Stepper->GetNextButton()->GetDesiredSize() == FVector2D(48.0, 48.0));
	TestTrue(TEXT("...and the dots"), Stepper->GetPips()->GetDesiredSize() == FVector2D(22.0, 6.0));

	Style->Look.PipSize = 0.f;
	Stepper->HandleThemeChanged();
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("Dots of size 0 take no room"), Stepper->GetPips()->GetDesiredSize().IsZero());
	Stepper->SetPrismStyle(nullptr);
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("Without the asset its own look is back"), Stepper->GetNextButton()->GetDesiredSize() == FVector2D(32.0, 32.0));

	Stepper->SetItems({ Stepper->GetItemAt(0) });
	Slate->SlatePrepass(1.f);
	TestTrue(TEXT("One option has no dots"), Stepper->GetPips()->GetDesiredSize().IsZero());
	Stepper->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismStepperInputTest, "PrismUI.Input.Stepper", PrismTests::Flags)
bool FPrismStepperInputTest::RunTest(const FString& Parameters)
{
	using namespace PrismStepperTestsPrivate;

	UPrismStepper* Stepper = MakeStepper({ INVTEXT("0"), INVTEXT("1"), INVTEXT("2"), INVTEXT("3"), INVTEXT("4") });
	if (!TestNotNull(TEXT("A stepper"), Stepper))
	{
		return false;
	}
	FFocusedStepper Focused(*Stepper);
	if (!TestTrue(TEXT("Its button takes focus"), Focused.Focused.IsValid()))
	{
		return false;
	}

	// One press is one step, however long it is held.
	for (const FKey& Right : { EKeys::Right, EKeys::Gamepad_DPad_Right })
	{
		const FString Name = Right.ToString();
		Stepper->SetSelectedIndex(1);
		TestTrue(Name + TEXT(" is a step"), Focused.KeyDown(Right) && Stepper->GetSelectedIndex() == 2);
		TestTrue(Name + TEXT(" held is taken too, so focus does not move on"), Focused.KeyDown(Right, /*bRepeat*/ true) && Focused.KeyDown(Right, /*bRepeat*/ true));
		TestEqual(Name + TEXT(" held is no further step"), Stepper->GetSelectedIndex(), 2);
		TestTrue(Name + TEXT(" pressed again is"), Focused.KeyDown(Right) && Stepper->GetSelectedIndex() == 3);
	}
	Focused.KeyDown(EKeys::Left);
	TestEqual(TEXT("Left is a step back"), Stepper->GetSelectedIndex(), 2);
	Stepper->SetSelectedIndex(0);
	TestTrue(TEXT("Left at the first option does nothing, and is taken"), Focused.KeyDown(EKeys::Left) && Stepper->GetSelectedIndex() == 0);
	for (const FKey& Other : { EKeys::Up, EKeys::Down, EKeys::Gamepad_DPad_Down, EKeys::Tab, EKeys::Enter })
	{
		TestFalse(Other.ToString() + TEXT(" is not the stepper's"), Focused.KeyDown(Other));
	}
	TestFalse(TEXT("The stick up and down moves focus on"), Focused.Navigate(EUINavigation::Down) || Focused.Navigate(EUINavigation::Up));

	// The stick: Slate repeats its navigation while it is pushed.
	const double Start = FApp::GetCurrentTime();
	double Now = Start;
	const auto HoldStick = [&](float Value)
	{
		for (int32 Index = 0; Index < 20; ++Index)
		{
			Now += 0.1;
			FApp::SetCurrentTime(Now);
			Focused.Stick(Value);
		}
	};
	Focused.Stick(0.f);
	Focused.Stick(0.9f);
	TestEqual(TEXT("The stick pushed is a step"), Stepper->GetSelectedIndex(), 1);
	HoldStick(0.9f);
	TestEqual(TEXT("Held for two seconds it is no further step"), Stepper->GetSelectedIndex(), 1);
	Focused.Stick(0.f);
	Focused.Stick(0.9f);
	TestEqual(TEXT("Let go and pushed again it is"), Stepper->GetSelectedIndex(), 2);
	Focused.Stick(0.2f);
	Focused.Stick(-0.9f);
	TestEqual(TEXT("To the left it is a step back"), Stepper->GetSelectedIndex(), 1);
	Focused.Stick(0.f);

	// The stick's first push went to the widget focus came from.
	FSlateApplication::Get().GetNavigationDirectionFromAnalog(FAnalogInputEvent(EKeys::Gamepad_LeftX, FModifierKeysState(), 0, false, 0, 0, 0.9f));
	HoldStick(0.9f);
	TestEqual(TEXT("A stick already pushed when focus comes is no step"), Stepper->GetSelectedIndex(), 1);
	Focused.Stick(0.f);
	Focused.Stick(0.9f);
	TestEqual(TEXT("...until it is let go"), Stepper->GetSelectedIndex(), 2);
	Focused.Stick(0.f);
	FApp::SetCurrentTime(Start);

	Stepper->SetIsInteractionEnabled(false);
	Focused.KeyDown(EKeys::Right);
	TestEqual(TEXT("A stepper that cannot be used takes no step"), Stepper->GetSelectedIndex(), 2);
	Stepper->ReleaseSlateResources(true);
	return true;
}

#endif
