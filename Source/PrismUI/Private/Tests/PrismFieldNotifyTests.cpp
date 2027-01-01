#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "IFieldNotificationClassDescriptor.h"
#include "INotifyFieldValueChanged.h"
#include "Slate/SPrismProgressBar.h"
#include "Slate/SPrismSlider.h"
#include "Slate/SPrismTextInput.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/UnrealType.h"
#include "Widgets/PrismBadge.h"
#include "Widgets/PrismCarousel.h"
#include "Widgets/PrismKeySelector.h"
#include "Widgets/PrismNumberBox.h"
#include "Widgets/PrismProgressBar.h"
#include "Widgets/PrismRadioGroup.h"
#include "Widgets/PrismSection.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismSlider.h"
#include "Widgets/PrismStepper.h"
#include "Widgets/PrismTabBar.h"
#include "Widgets/PrismTextInput.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * The widgets that hold a value tell view models when it changes, whoever changed it, and only then. A view model
 * bound both ways writes every change straight back, so a notification for an equal value would go round in circles.
 */
namespace PrismFieldNotifyTestsPrivate
{
	struct FValueProperty
	{
		UClass* WidgetClass;
		FName PropertyName;
	};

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

	/**
	 * A widget tree inside a user widget, as on a real screen. The engine keeps a widget's listeners in the user widget
	 * around it, so a widget made on its own cannot be bound.
	 */
	UWidgetTree* MakeWidgetTree()
	{
		UWorld* World = FindAnyWorld();
		const UPrismCheckBox* Host = World ? CreateWidget<UPrismCheckBox>(World, UPrismCheckBox::StaticClass()) : nullptr;
		return Host ? Host->WidgetTree : nullptr;
	}

	/**
	 * Stands in for a view model bound both ways to a widget's property. Like the engine's MVVM, it listens to the
	 * property's field, reads and writes through the property's getter and setter, and hands every change straight back.
	 */
	template <typename ValueType>
	class TBoundValue
	{
	public:
		TBoundValue(UWidget* InWidget, FName PropertyName)
			: Widget(InWidget)
			, Property(InWidget->GetClass()->FindPropertyByName(PropertyName))
		{
			const UE::FieldNotification::FFieldId Field = Widget->GetFieldNotificationDescriptor().GetField(Widget->GetClass(), PropertyName);
			if (Property && Field.IsValid())
			{
				Handle = Widget->AddFieldValueChangedDelegate(Field, INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateLambda(
					[this](UObject*, UE::FieldNotification::FFieldId)
					{
						Property->GetValue_InContainer(Widget, &Value);
						++Count;
						Write(Value);
					}));
			}
		}

		~TBoundValue()
		{
			if (Handle.IsValid())
			{
				const UE::FieldNotification::FFieldId Field = Widget->GetFieldNotificationDescriptor().GetField(Widget->GetClass(), Property->GetFName());
				Widget->RemoveFieldValueChangedDelegate(Field, Handle);
			}
		}

		/** What a binding does when the view model's own value changes. */
		void Write(const ValueType& InValue)
		{
			const ValueType Copy = InValue;
			Property->SetValue_InContainer(Widget, &Copy);
		}

		/** How often the widget said its value changed, since the last call. */
		int32 TakeCount()
		{
			const int32 Taken = Count;
			Count = 0;
			return Taken;
		}

		bool IsBound() const { return Handle.IsValid(); }

		ValueType Value = ValueType();

	private:
		UWidget* Widget;
		const FProperty* Property;
		FDelegateHandle Handle;
		int32 Count = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyContractTest, "PrismUI.FieldNotify.Contract", PrismTests::Flags)
bool FPrismFieldNotifyContractTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	const FValueProperty Values[] = {
		{ UPrismSlider::StaticClass(), TEXT("Value") },
		{ UPrismCheckBox::StaticClass(), TEXT("bChecked") },
		{ UPrismSwitch::StaticClass(), TEXT("bChecked") },
		{ UPrismRadioGroup::StaticClass(), TEXT("SelectedIndex") },
		{ UPrismTabBar::StaticClass(), TEXT("SelectedIndex") },
		{ UPrismSelect::StaticClass(), TEXT("SelectedIndex") },
		{ UPrismStepper::StaticClass(), TEXT("SelectedIndex") },
		{ UPrismTextInput::StaticClass(), TEXT("Text") },
		{ UPrismKeySelector::StaticClass(), TEXT("SelectedKey") },
		{ UPrismProgressBar::StaticClass(), TEXT("Percent") },
		{ UPrismBadge::StaticClass(), TEXT("Count") },
		{ UPrismSection::StaticClass(), TEXT("bExpanded") },
		{ UPrismCarousel::StaticClass(), TEXT("ActivePage") },
		{ UPrismNumberBox::StaticClass(), TEXT("Value") },
		{ UPrismNumberBox::StaticClass(), TEXT("WholeValue") },
	};
	for (const FValueProperty& Each : Values)
	{
		const FString Name = FString::Printf(TEXT("%s.%s"), *Each.WidgetClass->GetName(), *Each.PropertyName.ToString());
		const FProperty* Property = Each.WidgetClass->FindPropertyByName(Each.PropertyName);
		if (!TestTrue(Name + TEXT(" exists"), Property != nullptr))
		{
			continue;
		}
		// The engine's rules for a property bound both ways (MVVMBindingHelper.cpp): Blueprint can see it and write it.
		TestTrue(Name + TEXT(" can be read by a binding"), Property->HasAnyPropertyFlags(CPF_BlueprintVisible));
		TestFalse(Name + TEXT(" is read-only for a binding"), Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly));
		TestTrue(Name + TEXT(" is read through its getter"), Property->HasGetter());
		TestTrue(Name + TEXT(" is written through its setter"), Property->HasSetter());

		const UWidget* Default = Each.WidgetClass->GetDefaultObject<UWidget>();
		TestTrue(Name + TEXT(" tells when it changes"), Default->GetFieldNotificationDescriptor().GetField(Each.WidgetClass, Each.PropertyName).IsValid());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifySliderTest, "PrismUI.FieldNotify.Slider", PrismTests::Flags)
bool FPrismFieldNotifySliderTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put it in"), Tree))
	{
		return false;
	}
	UPrismSlider* Slider = NewObject<UPrismSlider>(Tree);
	Slider->SetRange(0.f, 100.f);
	TBoundValue<float> Bound(Slider, TEXT("Value"));
	if (!TestTrue(TEXT("The value can be bound"), Bound.IsBound()))
	{
		return false;
	}
	Bound.Write(20.f);
	TestTrue(TEXT("Off screen: a new value is told once"), Bound.TakeCount() == 1 && Slider->GetValue() == 20.f);

	const TSharedRef<SWidget> Slate = Slider->TakeWidget();
	TestEqual(TEXT("Coming on screen changes nothing"), Bound.TakeCount(), 0);

	// Slate works from 0 to 1. The way there and back must not change the number, or the view model would be told of a
	// change nobody made.
	int32 Inexact = 0;
	int32 NotOnce = 0;
	for (int32 Index = 1; Index <= 250; ++Index)
	{
		const float Wanted = static_cast<float>(Index) * 0.37f;
		Slider->SetValue(Wanted);
		Inexact += Slider->GetValue() != Wanted ? 1 : 0;
		NotOnce += Bound.TakeCount() != 1 ? 1 : 0;
	}
	TestEqual(TEXT("A value keeps the exact number it was given"), Inexact, 0);
	TestEqual(TEXT("...and is told once"), NotOnce, 0);

	Slider->SetValue(Slider->GetValue());
	TestEqual(TEXT("The same value is not told"), Bound.TakeCount(), 0);

	Slider->SetStepSize(10.f);
	TestTrue(TEXT("A step that moves the value is told"), Bound.TakeCount() == 1 && FMath::IsNearlyEqual(Slider->GetValue(), 90.f, 0.001f));
	Slider->SetValue(91.f);
	TestEqual(TEXT("A value that snaps back to the same step is not"), Bound.TakeCount(), 0);
	Slider->SetValue(30.f);
	TestTrue(TEXT("A value on a step keeps its exact number"), Bound.TakeCount() == 1 && Slider->GetValue() == 30.f);

	Slider->GetSlateSlider()->StepBy(1);
	TestTrue(TEXT("The user's change is told once"), Bound.TakeCount() == 1 && FMath::IsNearlyEqual(Bound.Value, 40.f, 0.001f));
	TestTrue(TEXT("...and writing it back moves nothing"), Slider->GetValue() == Bound.Value && FMath::IsNearlyEqual(Slider->GetSlateSlider()->GetValue(), 0.4f, 0.0001f));

	Slider->SetRange(0.f, 20.f);
	TestTrue(TEXT("A range that cuts the value is told"), Bound.TakeCount() == 1 && Bound.Value == 20.f);
	Slider->ReleaseSlateResources(true);

	// The Details panel writes the property as it is, without the setter.
	UPrismSlider* Edited = NewObject<UPrismSlider>(Tree);
	FindFieldChecked<FFloatProperty>(UPrismSlider::StaticClass(), TEXT("Value"))->SetPropertyValue_InContainer(Edited, 5.f);
	const TSharedRef<SWidget> EditedSlate = Edited->TakeWidget();
	TestEqual(TEXT("A value typed outside the range in the designer ends at the range"), Edited->GetValue(), 1.f);
	Edited->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyCheckBoxTest, "PrismUI.FieldNotify.CheckBox", PrismTests::Flags)
bool FPrismFieldNotifyCheckBoxTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the check box in"), World))
	{
		return false;
	}
	UPrismCheckBox* CheckBox = CreateWidget<UPrismCheckBox>(World, UPrismCheckBox::StaticClass());
	const TSharedRef<SWidget> Slate = CheckBox->TakeWidget();
	TBoundValue<bool> Bound(CheckBox, TEXT("bChecked"));
	if (!TestTrue(TEXT("The state can be bound"), Bound.IsBound()))
	{
		return false;
	}

	Bound.Write(true);
	TestTrue(TEXT("The view model checks it"), CheckBox->IsChecked() && CheckBox->GetSelected());
	TestEqual(TEXT("...and is told once"), Bound.TakeCount(), 1);
	CheckBox->SetIsChecked(true);
	TestEqual(TEXT("The same state is not told"), Bound.TakeCount(), 0);

	// A click ends in the same call as this one, made by CommonUI.
	CheckBox->SetIsSelected(false, /*bGiveClickFeedback*/ false);
	TestTrue(TEXT("A change through CommonUI is told once"), Bound.TakeCount() == 1 && !Bound.Value);

	CheckBox->SetIsChecked(true);
	Bound.TakeCount();
	CheckBox->ClearSelection();
	TestTrue(TEXT("So is CommonUI's quiet Clear Selection"), Bound.TakeCount() == 1 && !Bound.Value);

	CheckBox->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyRadioGroupTest, "PrismUI.FieldNotify.RadioGroup", PrismTests::Flags)
bool FPrismFieldNotifyRadioGroupTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put the groups in"), Tree))
	{
		return false;
	}
	UPrismRadioGroup* Group = NewObject<UPrismRadioGroup>(Tree);
	const TSharedRef<SWidget> Slate = Group->TakeWidget();
	TBoundValue<int32> Bound(Group, TEXT("SelectedIndex"));
	if (!TestTrue(TEXT("The index can be bound"), Bound.IsBound()))
	{
		return false;
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Group->AddOption(FText::AsNumber(Index));
	}
	TestTrue(TEXT("Adding options selects nothing and tells nothing"), Bound.TakeCount() == 0 && Group->GetSelectedIndex() == INDEX_NONE);

	Bound.Write(1);
	TestTrue(TEXT("The view model selects an option"), Bound.TakeCount() == 1 && Group->GetSelectedIndex() == 1);
	Group->SetSelectedIndex(1);
	TestEqual(TEXT("The same option is not told"), Bound.TakeCount(), 0);
	Group->GetOptionAt(2)->SetIsSelected(true, /*bGiveClickFeedback*/ false);
	TestTrue(TEXT("The user's choice is told once"), Bound.TakeCount() == 1 && Bound.Value == 2);

	Group->RemoveOptionAt(0);
	TestTrue(TEXT("The chosen option has a new index: told once"), Bound.TakeCount() == 1 && Bound.Value == 1);
	Group->RemoveOptionAt(1);
	TestTrue(TEXT("The chosen option is gone: told once"), Bound.TakeCount() == 1 && Bound.Value == INDEX_NONE);
	Bound.Write(0);
	Bound.TakeCount();
	Bound.Write(INDEX_NONE);
	TestTrue(TEXT("The view model clears the selection"), Bound.TakeCount() == 1 && Group->GetSelectedIndex() == INDEX_NONE);

	// A tab bar always has a tab selected. When tabs come or go it refills its group, which selects the first tab on the
	// way; the view model must not hear of that one.
	UPrismTabBar* Tabs = NewObject<UPrismTabBar>(Tree);
	const TSharedRef<SWidget> TabsSlate = Tabs->TakeWidget();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Tabs->AddTab(FText::AsNumber(Index));
	}
	Tabs->SetSelectedIndex(2);
	TBoundValue<int32> BoundTab(Tabs, TEXT("SelectedIndex"));
	Tabs->AddTab(FText::AsNumber(3));
	TestTrue(TEXT("A new tab leaves the selection and tells nothing"), BoundTab.TakeCount() == 0 && Tabs->GetSelectedIndex() == 2);
	Tabs->SelectNextTab();
	TestTrue(TEXT("The next tab is told once"), BoundTab.TakeCount() == 1 && BoundTab.Value == 3);
	Tabs->RemoveOptionAt(3);
	TestTrue(TEXT("Its removal selects the first tab, told once"), BoundTab.TakeCount() == 1 && BoundTab.Value == 0);

	// Protected in UStackBox, public in UWidget.
	static_cast<UWidget*>(Group)->ReleaseSlateResources(true);
	static_cast<UWidget*>(Tabs)->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifySelectTest, "PrismUI.FieldNotify.Select", PrismTests::Flags)
bool FPrismFieldNotifySelectTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the select in"), World))
	{
		return false;
	}
	UPrismSelect* Select = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());
	const TSharedRef<SWidget> Slate = Select->TakeWidget();
	TBoundValue<int32> Bound(Select, TEXT("SelectedIndex"));
	if (!TestTrue(TEXT("The index can be bound"), Bound.IsBound()))
	{
		return false;
	}
	TArray<UObject*> Items;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Items.Add(Select->AddOption(FText::AsNumber(Index)));
	}
	TestEqual(TEXT("Adding options tells nothing"), Bound.TakeCount(), 0);

	Bound.Write(2);
	TestTrue(TEXT("The view model selects an item"), Bound.TakeCount() == 1 && Select->GetSelectedItem() == Items[2]);
	Select->SetSelectedIndex(2);
	TestEqual(TEXT("The same item is not told"), Bound.TakeCount(), 0);
	Select->ChooseItem(Items[3]);
	TestTrue(TEXT("The user's choice is told once"), Bound.TakeCount() == 1 && Bound.Value == 3);

	Select->RemoveItem(Items[0]);
	TestTrue(TEXT("The chosen item has a new index: told once"), Bound.TakeCount() == 1 && Bound.Value == 2);
	TestTrue(TEXT("...and stays chosen"), Select->GetSelectedItem() == Items[3]);
	Select->ClearItems();
	TestTrue(TEXT("The chosen item is gone: told once"), Bound.TakeCount() == 1 && Bound.Value == INDEX_NONE);

	Select->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyStepperTest, "PrismUI.FieldNotify.Stepper", PrismTests::Flags)
bool FPrismFieldNotifyStepperTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the stepper in"), World))
	{
		return false;
	}
	UPrismStepper* Stepper = CreateWidget<UPrismStepper>(World, UPrismStepper::StaticClass());
	const TSharedRef<SWidget> Slate = Stepper->TakeWidget();
	TBoundValue<int32> Bound(Stepper, TEXT("SelectedIndex"));
	if (!TestTrue(TEXT("The index can be bound"), Bound.IsBound()))
	{
		return false;
	}
	TArray<UObject*> Items;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Items.Add(Stepper->AddOption(FText::AsNumber(Index)));
	}
	TestEqual(TEXT("Adding options tells nothing, so a saved index is not written over"), Bound.TakeCount(), 0);

	Bound.Write(2);
	TestTrue(TEXT("The view model selects an option"), Bound.TakeCount() == 1 && Stepper->GetSelectedItem() == Items[2]);
	Stepper->SetSelectedIndex(2);
	TestEqual(TEXT("The same option is not told"), Bound.TakeCount(), 0);
	Stepper->SelectNext();
	TestTrue(TEXT("A step is told once"), Bound.TakeCount() == 1 && Bound.Value == 3);
	Stepper->SelectNext();
	TestEqual(TEXT("A step that leads nowhere is not told"), Bound.TakeCount(), 0);

	Stepper->RemoveItem(Items[0]);
	TestTrue(TEXT("The selected option has a new index: told once"), Bound.TakeCount() == 1 && Bound.Value == 2);
	Stepper->ClearItems();
	TestTrue(TEXT("The selected option is gone: told once"), Bound.TakeCount() == 1 && Bound.Value == INDEX_NONE);

	Stepper->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifySectionTest, "PrismUI.FieldNotify.Section", PrismTests::Flags)
bool FPrismFieldNotifySectionTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the section in"), World))
	{
		return false;
	}
	UPrismSection* Section = CreateWidget<UPrismSection>(World, UPrismSection::StaticClass());
	const TSharedRef<SWidget> Slate = Section->TakeWidget();
	TBoundValue<bool> Bound(Section, TEXT("bExpanded"));
	if (!TestTrue(TEXT("Whether it is open can be bound"), Bound.IsBound()))
	{
		return false;
	}
	Section->SetCollapsible(true);
	TestEqual(TEXT("Becoming collapsible tells nothing, so a saved state is not written over"), Bound.TakeCount(), 0);
	Bound.Write(false);
	TestTrue(TEXT("The view model closes it"), Bound.TakeCount() == 1 && !Section->IsContentShown());
	Section->SetExpanded(false);
	TestEqual(TEXT("The same state is not told"), Bound.TakeCount(), 0);
	Section->GetToggle()->OnClicked().Broadcast();
	TestTrue(TEXT("The player's click is told once"), Bound.TakeCount() == 1 && Bound.Value);

	Section->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyTextInputTest, "PrismUI.FieldNotify.TextInput", PrismTests::Flags)
bool FPrismFieldNotifyTextInputTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put it in"), Tree))
	{
		return false;
	}
	UPrismTextInput* Input = NewObject<UPrismTextInput>(Tree);
	const TSharedRef<SWidget> Slate = Input->TakeWidget();
	TBoundValue<FText> Bound(Input, TEXT("Text"));
	if (!TestTrue(TEXT("The text can be bound"), Bound.IsBound()))
	{
		return false;
	}

	Bound.Write(FText::FromString(TEXT("Crow")));
	TestTrue(TEXT("The view model sets the text"), Bound.TakeCount() == 1 && Input->GetText().ToString() == TEXT("Crow"));
	// A view model often keeps an FString, so what comes back is another FText that reads the same.
	Input->SetText(FText::FromString(TEXT("Crow")));
	TestEqual(TEXT("A text that reads the same is not told"), Bound.TakeCount(), 0);

	Input->SetMaxLength(3);
	TestTrue(TEXT("A limit that cuts the text is told"), Bound.TakeCount() == 1 && Bound.Value.ToString() == TEXT("Cro"));
	Input->SetMaxLength(0);
	Input->SetText(FText::GetEmpty());
	Bound.TakeCount();

	// Typing, with every letter handed back while the caret is behind it. If that moved the caret, the letters would
	// come out in another order.
	const TSharedPtr<SWidget> Editable = Input->GetSlateTextInput()->GetEditableWidget();
	const FString Typed(TEXT("Prism"));
	for (int32 Index = 0; Index < Typed.Len(); ++Index)
	{
		Editable->OnKeyChar(FGeometry(), FCharacterEvent(Typed[Index], FModifierKeysState(), 0, false));
	}
	TestEqual(TEXT("The user's text arrives in order"), Input->GetText().ToString(), Typed);
	TestEqual(TEXT("...in the view model too"), Bound.Value.ToString(), Typed);
	TestEqual(TEXT("...told once for each letter"), Bound.TakeCount(), Typed.Len());

	Input->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyKeySelectorTest, "PrismUI.FieldNotify.KeySelector", PrismTests::Flags)
bool FPrismFieldNotifyKeySelectorTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the selector in"), World))
	{
		return false;
	}
	UPrismKeySelector* Selector = CreateWidget<UPrismKeySelector>(World, UPrismKeySelector::StaticClass());
	const TSharedRef<SWidget> Slate = Selector->TakeWidget();
	TBoundValue<FInputChord> Bound(Selector, TEXT("SelectedKey"));
	if (!TestTrue(TEXT("The key can be bound"), Bound.IsBound()))
	{
		return false;
	}

	Bound.Write(FInputChord(EKeys::H));
	TestTrue(TEXT("The view model sets the key"), Bound.TakeCount() == 1 && Selector->GetSelectedKey() == FInputChord(EKeys::H));
	Selector->SetSelectedKey(FInputChord(EKeys::H));
	TestEqual(TEXT("The same key is not told"), Bound.TakeCount(), 0);

	Selector->StartListening();
	Selector->HandleCapturedKeyDown(EKeys::ThumbMouseButton, /*bIsRepeat*/ false);
	TestFalse(TEXT("A pressed key ends the wait"), Selector->IsListening());
	TestTrue(TEXT("...and is told once"), Bound.TakeCount() == 1 && Bound.Value == FInputChord(EKeys::ThumbMouseButton));

	Selector->StartListening();
	Selector->HandleCapturedKeyDown(EKeys::ThumbMouseButton, /*bIsRepeat*/ false);
	TestEqual(TEXT("Pressing the key it already has is not told"), Bound.TakeCount(), 0);
	Selector->StartListening();
	Selector->CancelListening();
	TestEqual(TEXT("Nor is a cancelled wait"), Bound.TakeCount(), 0);

	Selector->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyProgressBarTest, "PrismUI.FieldNotify.ProgressBar", PrismTests::Flags)
bool FPrismFieldNotifyProgressBarTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put it in"), Tree))
	{
		return false;
	}
	UPrismProgressBar* Bar = NewObject<UPrismProgressBar>(Tree);
	const TSharedRef<SWidget> Slate = Bar->TakeWidget();
	TBoundValue<float> Bound(Bar, TEXT("Percent"));
	if (!TestTrue(TEXT("The value can be bound"), Bound.IsBound()))
	{
		return false;
	}

	Bound.Write(0.9f);
	TestTrue(TEXT("The view model sets the value"), Bound.TakeCount() == 1 && Bar->GetPercent() == 0.9f);
	TestTrue(TEXT("...with the style's transition, as Set Percent does"), Bar->GetSlateProgressBar()->IsAnimating());
	Bar->SetPercent(0.9f);
	TestEqual(TEXT("The same value is not told"), Bound.TakeCount(), 0);
	Bar->SetPercent(3.f, /*bAnimate*/ false);
	TestTrue(TEXT("A value past the end is told as the end"), Bound.TakeCount() == 1 && Bound.Value == 1.f);
	Bar->SetPercent(2.f);
	TestEqual(TEXT("...and once there, no more"), Bound.TakeCount(), 0);

	Bar->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyBadgeTest, "PrismUI.FieldNotify.Badge", PrismTests::Flags)
bool FPrismFieldNotifyBadgeTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put it in"), Tree))
	{
		return false;
	}
	UPrismBadge* Badge = NewObject<UPrismBadge>(Tree);
	const TSharedRef<SWidget> Slate = Badge->TakeWidget();
	TBoundValue<int32> Bound(Badge, TEXT("Count"));
	if (!TestTrue(TEXT("The value can be bound"), Bound.IsBound()))
	{
		return false;
	}

	Bound.Write(7);
	TestTrue(TEXT("The view model sets the count"), Bound.TakeCount() == 1 && Badge->GetCount() == 7);
	Badge->SetCount(7);
	TestEqual(TEXT("The same count is not told"), Bound.TakeCount(), 0);
	Badge->SetCount(-2);
	TestTrue(TEXT("A count below 0 is told as 0"), Bound.TakeCount() == 1 && Bound.Value == 0);

	Badge->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyCarouselTest, "PrismUI.FieldNotify.Carousel", PrismTests::Flags)
bool FPrismFieldNotifyCarouselTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put it in"), Tree))
	{
		return false;
	}
	UPrismCarousel* Carousel = Tree->ConstructWidget<UPrismCarousel>();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Carousel->AddChild(Tree->ConstructWidget<UPrismShape>());
	}
	const TSharedRef<SWidget> Slate = Carousel->TakeWidget();
	TBoundValue<int32> Bound(Carousel, TEXT("ActivePage"));
	TestTrue(TEXT("The page can be bound"), Bound.IsBound());
	Carousel->NextPage();
	TestEqual(TEXT("A page the player turns is told once"), Bound.TakeCount(), 1);
	TestEqual(TEXT("... with its number"), Bound.Value, 1);
	Bound.Write(2);
	TestEqual(TEXT("The view model turns pages too"), Carousel->GetActivePage(), 2);
	TestEqual(TEXT("... told once"), Bound.TakeCount(), 1);
	Bound.Write(2);
	TestEqual(TEXT("The same page again is no news"), Bound.TakeCount(), 0);
	Carousel->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFieldNotifyNumberBoxTest, "PrismUI.FieldNotify.NumberBox", PrismTests::Flags)
bool FPrismFieldNotifyNumberBoxTest::RunTest(const FString& Parameters)
{
	using namespace PrismFieldNotifyTestsPrivate;

	UWidgetTree* Tree = MakeWidgetTree();
	if (!TestNotNull(TEXT("A widget tree to put it in"), Tree))
	{
		return false;
	}
	UPrismNumberBox* Box = Tree->ConstructWidget<UPrismNumberBox>();
	const TSharedRef<SWidget> Slate = Box->TakeWidget();
	const auto Press = [&Slate](const FKey& Pressed)
	{
		Slate->OnKeyDown(FGeometry(), FKeyEvent(Pressed, FModifierKeysState(), 0, false, 0, 0));
		Slate->OnKeyUp(FGeometry(), FKeyEvent(Pressed, FModifierKeysState(), 0, false, 0, 0));
	};
	{
		TBoundValue<double> Bound(Box, TEXT("Value"));
		TestTrue(TEXT("The number can be bound"), Bound.IsBound());
		Press(EKeys::Right);
		TestEqual(TEXT("A step of the player is told once"), Bound.TakeCount(), 1);
		TestEqual(TEXT("... with the number"), Bound.Value, 1.0);
		Bound.Write(1000.0);
		TestEqual(TEXT("A number outside the limits comes back as the limit"), Bound.Value, 100.0);
		TestEqual(TEXT("... told once"), Bound.TakeCount(), 1);
		Bound.Write(100.0);
		TestEqual(TEXT("The same number again is no news"), Bound.TakeCount(), 0);
	}
	{
		TBoundValue<int32> Bound(Box, TEXT("WholeValue"));
		TestTrue(TEXT("A whole number can be bound"), Bound.IsBound());
		Press(EKeys::Left);
		TestEqual(TEXT("A step is told as a whole number"), Bound.Value, 99);
		Bound.Write(35);
		TestEqual(TEXT("The view model writes it too"), Box->GetValue(), 35.0);
		TestEqual(TEXT("... told once each"), Bound.TakeCount(), 2);
		Box->SetRange(0.0, 1.0e12);
		Box->SetValue(1.0e12);
		TestEqual(TEXT("A number too large for it is the largest it can be"), Bound.Value, MAX_int32);
		TestEqual(TEXT("... and the number itself stays"), Box->GetValue(), 1.0e12);
		Box->SetValueFormat(INVTEXT("{Value}"), 1);
		Box->SetSteps(0.5, 1.0);
		Box->SetValue(2.5);
		TestEqual(TEXT("A half is told as the whole number below it"), Bound.Value, 2);
		TestEqual(TEXT("... and stays in the box"), Box->GetValue(), 2.5);
	}
	Box->ReleaseSlateResources(true);
	return true;
}

#endif
