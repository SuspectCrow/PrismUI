#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/HorizontalBoxSlot.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Slate/SPrismShape.h"
#include "Slate/SPrismToggleMark.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismRadioGroup.h"
#include "Components/WidgetSwitcher.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelectionControls.h"
#include "Widgets/PrismTabBar.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSelectionTestsPrivate
{
	bool HasFill(const FPrismShapeDesc& Desc, const FLinearColor& Color)
	{
		return Desc.Fills.Num() >= 1 && PrismTests::NearlyEqual(Desc.Fills[0].Color, Color);
	}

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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismToggleMarkTest, "PrismUI.Selection.Mark", PrismTests::Flags)
bool FPrismToggleMarkTest::RunTest(const FString& Parameters)
{
	FPrismResolvedTransition Linear;
	Linear.Duration = 0.2f;
	Linear.Curve = FPrismEasingCurve(EPrismEasing::Linear);

	const TSharedRef<SPrismToggleMark> Mark = SNew(SPrismToggleMark).Kind(EPrismIndicatorKind::Switch);
	TestEqual(TEXT("Off at first"), Mark->GetAmount(), 0.f, 0.0001f);

	Mark->SetAmount(1.f);
	TestTrue(TEXT("Without a transition the mark is on at once"), !Mark->IsAnimating() && FMath::IsNearlyEqual(Mark->GetAmount(), 1.f));

	Mark->SetAmount(0.f, Linear);
	TestTrue(TEXT("With a transition it animates"), Mark->IsAnimating());
	TestEqual(TEXT("Nothing moves until time passes"), Mark->GetAmount(), 1.f, 0.0001f);
	Mark->AdvanceTime(0.1f);
	TestEqual(TEXT("Half way"), Mark->GetAmount(), 0.5f, 0.001f);

	// Toggling back mid-way continues from where the mark is.
	Mark->SetAmount(1.f, Linear);
	TestEqual(TEXT("A change mid-way does not jump"), Mark->GetAmount(), 0.5f, 0.001f);
	Mark->AdvanceTime(1.f);
	TestTrue(TEXT("The animation ends on the target"), !Mark->IsAnimating() && FMath::IsNearlyEqual(Mark->GetAmount(), 1.f));

	Mark->SetAmount(1.f, Linear);
	TestFalse(TEXT("Setting the amount it already has starts nothing"), Mark->IsAnimating());

	// A 36 x 20 switch: a 16 px thumb, 2 px from the edge at either end.
	FVector2f Position;
	float Diameter = 0.f;
	SPrismToggleMark::ComputeThumb(FVector2f(36.f, 20.f), 0.f, Position, Diameter);
	TestTrue(TEXT("Thumb off: at the left"), FMath::IsNearlyEqual(Diameter, 16.f) && Position.Equals(FVector2f(2.f, 2.f), 0.01f));
	SPrismToggleMark::ComputeThumb(FVector2f(36.f, 20.f), 1.f, Position, Diameter);
	TestTrue(TEXT("Thumb on: at the right"), Position.Equals(FVector2f(18.f, 2.f), 0.01f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismIndicatorWidgetTest, "PrismUI.Widgets.Indicator", PrismTests::Flags)
bool FPrismIndicatorWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectionTestsPrivate;

	UPrismIndicator* Widget = NewObject<UPrismIndicator>(GetTransientPackage());
	{
		const TSharedRef<SWidget> Slate = Widget->TakeWidget();
		const TSharedPtr<SPrismShape> Shape = Widget->GetSlateShape();
		const TSharedPtr<SPrismToggleMark> Mark = Widget->GetSlateMark();
		if (!TestTrue(TEXT("The indicator has a shape and a mark"), Shape.IsValid() && Mark.IsValid()))
		{
			return false;
		}
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(Widget);

		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A check indicator is 20 x 20"), Slate->GetDesiredSize().Equals(FVector2D(20.0, 20.0), 0.01f));
		TestTrue(TEXT("Off: surface fill, mark off"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Surface"))) && Mark->GetAmount() == 0.f);

		Widget->SetState(EPrismWidgetState::Selected, true, /*bAnimate*/ false);
		TestTrue(TEXT("Selected without animation: primary fill, mark on"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Primary"))) && Mark->GetAmount() == 1.f);
		TestEqual(TEXT("Selected: the border is gone"), Shape->GetShape().Strokes.Num(), 0);

		Widget->SetState(EPrismWidgetState::Selected, false);
		TestTrue(TEXT("Deselecting animates shape and mark together"), Shape->IsTransitioning() && Mark->IsAnimating());
		Shape->AdvanceTransition(10.f);
		Mark->AdvanceTime(10.f);
		TestTrue(TEXT("The animation ends off"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Surface"))) && Mark->GetAmount() == 0.f);

		Widget->SetKind(EPrismIndicatorKind::Switch);
		Slate->SlatePrepass(1.f);
		TestTrue(TEXT("A switch is 36 x 20"), Slate->GetDesiredSize().Equals(FVector2D(36.0, 20.0), 0.01f));
		TestTrue(TEXT("The mark follows the kind"), Mark->GetKind() == EPrismIndicatorKind::Switch);
		TestTrue(TEXT("A switch that is off has a filled track"), HasFill(Shape->GetShape(), Theme->GetColor(TEXT("Border.Strong"))));
	}
	Widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismCheckBoxWidgetTest, "PrismUI.Widgets.CheckBox", PrismTests::Flags)
bool FPrismCheckBoxWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();

	UPrismCheckBox* CheckBox = CreateWidget<UPrismCheckBox>(World, UPrismCheckBox::StaticClass());
	if (!TestNotNull(TEXT("The check box is created without a Blueprint"), CheckBox))
	{
		return false;
	}
	{
		const TSharedRef<SWidget> Slate = CheckBox->TakeWidget();
		UPrismIndicator* Indicator = CheckBox->GetIndicator();
		UPrismText* Label = CheckBox->GetLabel();
		if (!TestTrue(TEXT("It built an indicator and a label"), Indicator && Label))
		{
			return false;
		}
		TestEqual(TEXT("Check box, indicator and label register for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 3);
		TestTrue(TEXT("The indicator is a check"), Indicator->GetKind() == EPrismIndicatorKind::Check);
		const UHorizontalBoxSlot* LabelSlot = Cast<UHorizontalBoxSlot>(Label->Slot);
		TestTrue(TEXT("The label keeps the theme's distance from it"), LabelSlot
			&& LabelSlot->GetPadding() == FMargin(FPrismThemeRegistry::ResolveTheme(CheckBox)->GetNumber(TEXT("Spacing.2"), 0.f), 0.f, 0.f, 0.f) && LabelSlot->GetPadding().Left > 0.f);
		TestFalse(TEXT("Unchecked at first"), CheckBox->IsChecked());

		// Not a UObject delegate target, so the event is observed through the state it reports.
		CheckBox->SetIsChecked(true);
		TestTrue(TEXT("Checked from code"), CheckBox->IsChecked());
		TestTrue(TEXT("Checked is CommonUI's selected"), CheckBox->GetSelected());
		TestTrue(TEXT("The indicator shows the selected state"), Indicator->HasState(EPrismWidgetState::Selected));
		TestEqual(TEXT("The mark is on its way on"), Indicator->GetSlateMark()->GetTargetAmount(), 1.f, 0.0001f);

		CheckBox->SetIsChecked(false);
		TestFalse(TEXT("Unchecked from code"), CheckBox->IsChecked());
		TestFalse(TEXT("The indicator follows"), Indicator->HasState(EPrismWidgetState::Selected));

		TestTrue(TEXT("The label is shown"), Label->GetVisibility() != ESlateVisibility::Collapsed);
		CheckBox->SetLabelText(FText::GetEmpty());
		TestTrue(TEXT("An empty label is collapsed"), Label->GetVisibility() == ESlateVisibility::Collapsed);
		CheckBox->SetLabelText(FText::FromString(TEXT("Subtitles")));
		TestEqual(TEXT("The label text is set"), Label->GetText().ToString(), FString(TEXT("Subtitles")));

		CheckBox->SetIsEnabled(false);
		TestTrue(TEXT("Disabled is shown on the indicator"), Indicator->HasState(EPrismWidgetState::Disabled));
		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(CheckBox);
		TestTrue(TEXT("Disabled: the label takes the disabled colour"), PrismTests::NearlyEqual(Label->GetColorAndOpacity().GetSpecifiedColor(), Theme->GetColor(TEXT("Text.Disabled"))));
		CheckBox->SetIsEnabled(true);
		TestTrue(TEXT("Enabled again: the label colour is back"), PrismTests::NearlyEqual(Label->GetColorAndOpacity().GetSpecifiedColor(), Theme->GetColor(TEXT("Text.Primary"))));
	}
	CheckBox->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters all three"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);

	UPrismSwitch* Switch = CreateWidget<UPrismSwitch>(World, UPrismSwitch::StaticClass());
	if (TestNotNull(TEXT("The switch is created"), Switch))
	{
		Switch->TakeWidget();
		TestTrue(TEXT("A switch has a switch indicator"), Switch->GetIndicator() && Switch->GetIndicator()->GetKind() == EPrismIndicatorKind::Switch);
		Switch->ReleaseSlateResources(true);
	}

	UPrismRadioButton* Radio = CreateWidget<UPrismRadioButton>(World, UPrismRadioButton::StaticClass());
	if (TestNotNull(TEXT("The radio button is created"), Radio))
	{
		Radio->TakeWidget();
		TestTrue(TEXT("A radio button has a radio indicator"), Radio->GetIndicator() && Radio->GetIndicator()->GetKind() == EPrismIndicatorKind::Radio);
		Radio->SetIsSelected(true);
		Radio->SetIsSelected(false);
		TestTrue(TEXT("A radio button cannot be switched off by itself"), Radio->GetSelected());
		Radio->ReleaseSlateResources(true);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismRadioGroupWidgetTest, "PrismUI.Widgets.RadioGroup", PrismTests::Flags)
bool FPrismRadioGroupWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}

	// Options are created as children of a user widget, as they are in a real screen. UUserWidget itself is abstract,
	// so a Prism widget that builds its own tree stands in for the screen.
	UPrismCheckBox* Host = CreateWidget<UPrismCheckBox>(World, UPrismCheckBox::StaticClass());
	if (!TestTrue(TEXT("A host widget with a widget tree"), Host && Host->WidgetTree))
	{
		return false;
	}
	UPrismRadioGroup* Group = Host->WidgetTree->ConstructWidget<UPrismRadioGroup>(UPrismRadioGroup::StaticClass());

	TestEqual(TEXT("Empty at first"), Group->GetOptionCount(), 0);
	TestEqual(TEXT("Nothing selected"), Group->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));

	UCommonButtonBase* First = Group->AddOption(FText::FromString(TEXT("Low")));
	// A widget that is not a button sits between the options and does not count.
	Group->AddChildToStackBox(Host->WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass()));
	UCommonButtonBase* Second = Group->AddOption(FText::FromString(TEXT("Medium")));
	UCommonButtonBase* Third = Group->AddOption(FText::FromString(TEXT("High")));
	if (!TestTrue(TEXT("Options are created"), First && Second && Third))
	{
		return false;
	}
	TestEqual(TEXT("Three options, the text between them is not one"), Group->GetOptionCount(), 3);
	TestTrue(TEXT("Options are radio buttons by default"), First->IsA<UPrismRadioButton>());
	TestEqual(TEXT("The label is set on the option"), CastChecked<UPrismRadioButton>(Second)->GetLabelText().ToString(), FString(TEXT("Medium")));
	TestTrue(TEXT("Options keep their order"), Group->GetOptionAt(0) == First && Group->GetOptionAt(1) == Second && Group->GetOptionAt(2) == Third);
	TestEqual(TEXT("Adding options selects nothing"), Group->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));

	Group->SetSelectedIndex(1);
	TestEqual(TEXT("Selected by index"), Group->GetSelectedIndex(), 1);
	TestTrue(TEXT("The selected option is reported"), Group->GetSelectedOption() == Second && Second->GetSelected());

	// Selecting an option directly, as a click does, deselects the other one.
	Third->SetIsSelected(true);
	TestEqual(TEXT("Selecting another option moves the selection"), Group->GetSelectedIndex(), 2);
	TestFalse(TEXT("The previous option is deselected"), Second->GetSelected());

	Group->ClearSelection();
	TestEqual(TEXT("The selection can be cleared"), Group->GetSelectedIndex(), static_cast<int32>(INDEX_NONE));
	TestFalse(TEXT("No option is left selected"), First->GetSelected() || Second->GetSelected() || Third->GetSelected());

	Group->SetSelectedIndex(2);
	Group->SetSelectionRequired(true);
	Group->ClearSelection();
	TestEqual(TEXT("A required selection cannot be cleared"), Group->GetSelectedIndex(), 2);

	Group->RemoveOptionAt(2);
	TestEqual(TEXT("An option is removed"), Group->GetOptionCount(), 2);
	TestTrue(TEXT("With a required selection, removing the selected option selects another"), Group->GetSelectedIndex() != INDEX_NONE);

	Group->ClearOptions();
	TestEqual(TEXT("All options are removed"), Group->GetOptionCount(), 0);
	TestEqual(TEXT("The text that is not an option stays"), Group->GetChildrenCount(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTabBarWidgetTest, "PrismUI.Widgets.TabBar", PrismTests::Flags)
bool FPrismTabBarWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectionTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	UPrismCheckBox* Host = CreateWidget<UPrismCheckBox>(World, UPrismCheckBox::StaticClass());
	if (!TestTrue(TEXT("A host widget with a widget tree"), Host && Host->WidgetTree))
	{
		return false;
	}
	UPrismTabBar* Tabs = Host->WidgetTree->ConstructWidget<UPrismTabBar>(UPrismTabBar::StaticClass());
	UWidgetSwitcher* Switcher = Host->WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	Tabs->SetLinkedSwitcher(Switcher);

	UCommonButtonBase* First = Tabs->AddTab(FText::FromString(TEXT("Video")), Host->WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass()));
	UCommonButtonBase* Second = Tabs->AddTab(FText::FromString(TEXT("Audio")), Host->WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass()));
	UCommonButtonBase* Third = Tabs->AddTab(FText::FromString(TEXT("Controls")), Host->WidgetTree->ConstructWidget<UPrismText>(UPrismText::StaticClass()));
	if (!TestTrue(TEXT("Tabs are created"), First && Second && Third))
	{
		return false;
	}
	TestTrue(TEXT("Tabs are Prism Buttons by default"), First->IsA<UPrismButton>());
	TestEqual(TEXT("Each tab's content became a page"), Switcher->GetNumWidgets(), 3);
	TestEqual(TEXT("A tab bar always has a selection: the first tab"), Tabs->GetSelectedIndex(), 0);
	TestEqual(TEXT("The switcher shows the first page"), Switcher->GetActiveWidgetIndex(), 0);

	Tabs->SetSelectedIndex(2);
	TestEqual(TEXT("Selecting a tab switches the page"), Switcher->GetActiveWidgetIndex(), 2);

	Tabs->SelectNextTab(/*bWrap*/ true);
	TestEqual(TEXT("Next wraps to the first tab"), Tabs->GetSelectedIndex(), 0);
	TestEqual(TEXT("...and the page follows"), Switcher->GetActiveWidgetIndex(), 0);

	Tabs->SelectPreviousTab(/*bWrap*/ false);
	TestEqual(TEXT("Previous without wrap stays on the first tab"), Tabs->GetSelectedIndex(), 0);

	Second->SetIsSelected(true);
	TestEqual(TEXT("Clicking a tab (selecting its button) switches the page"), Switcher->GetActiveWidgetIndex(), 1);

	Tabs->ClearSelection();
	TestEqual(TEXT("The selection cannot be cleared"), Tabs->GetSelectedIndex(), 1);
	return true;
}

#endif
