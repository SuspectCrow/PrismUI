#include "Blueprint/UserWidget.h"
#include "Core/PrismTheme.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SPrismScrollBar.h"
#include "Styles/PrismScrollStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismIcon.h"
#include "Widgets/PrismIndicator.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismText.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "InputCoreTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismSelectTestsPrivate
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

	/** Sets a protected bool the designer edits, as the designer would. */
	void SetBoolProperty(UPrismSelect* Select, FName Name, bool bValue)
	{
		if (FBoolProperty* Property = FindFProperty<FBoolProperty>(UPrismSelect::StaticClass(), Name))
		{
			Property->SetPropertyValue_InContainer(Select, bValue);
		}
	}

	FReply PressKey(const TSharedRef<SWidget>& Widget, const FKey& Key, bool bShiftDown = false)
	{
		const FModifierKeysState Modifiers(bShiftDown, false, false, false, false, false, false, false, false);
		const FKeyEvent Event(Key, Modifiers, /*UserIndex*/ 0, /*bIsRepeat*/ false, /*CharacterCode*/ 0, /*KeyCode*/ 0);
		return Widget->OnPreviewKeyDown(FGeometry(), Event);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSelectWidgetTest, "PrismUI.Widgets.Select", PrismTests::Flags)
bool FPrismSelectWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	UPrismSelect* Select = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());
	if (!TestNotNull(TEXT("The select is created without a Blueprint"), Select))
	{
		return false;
	}
	const TSharedRef<SWidget> Slate = Select->TakeWidget();
	UPrismSelectHeader* Header = Select->GetHeader();
	if (!TestTrue(TEXT("It built a header with a label"), Header && Header->GetLabel()))
	{
		return false;
	}
	TestFalse(TEXT("Closed at first"), Select->IsOpen());
	TestNull(TEXT("A closed select has no dropdown"), Select->GetMenu());

	UPrismSelectOption* Easy = Select->AddOption(FText::FromString(TEXT("Easy")), TEXT("Easy"));
	UPrismSelectOption* Normal = Select->AddOption(FText::FromString(TEXT("Normal")), TEXT("Normal"));
	UPrismSelectOption* Hard = Select->AddOption(FText::FromString(TEXT("Hard")), TEXT("Hard"));
	TestEqual(TEXT("Three items"), Select->GetItemCount(), 3);
	TestTrue(TEXT("Options are found by value"), Select->FindOption(TEXT("Normal")) == Normal);
	TestNull(TEXT("An unknown value finds nothing"), Select->FindOption(TEXT("Nightmare")));
	TestEqual(TEXT("An option's text is its label"), Select->GetItemText(Hard).ToString(), FString(TEXT("Hard")));
	Select->AddItem(Easy);
	TestEqual(TEXT("An item is added only once"), Select->GetItemCount(), 3);

	// Single selection.
	TestNull(TEXT("Nothing selected at first"), Select->GetSelectedItem());
	TestEqual(TEXT("No selected index"), Select->GetSelectedIndex(), INDEX_NONE);
	Select->SetSelectedIndex(1);
	TestTrue(TEXT("Selected by index"), Select->GetSelectedItem() == Normal && Select->GetSelectedIndex() == 1);
	TestEqual(TEXT("The header shows the choice"), Header->GetLabel()->GetText().ToString(), FString(TEXT("Normal")));
	Select->SetItemSelected(Hard, true);
	TestTrue(TEXT("Without Multi Select, selecting one deselects the other"), Select->GetSelectedItems().Num() == 1 && Select->IsItemSelected(Hard));
	Select->ChooseItem(Hard);
	TestTrue(TEXT("Choosing the selected item keeps it without Allow Clear"), Select->IsItemSelected(Hard));
	SetBoolProperty(Select, TEXT("bAllowClear"), true);
	Select->ChooseItem(Hard);
	TestNull(TEXT("With Allow Clear, choosing it again clears the choice"), Select->GetSelectedItem());
	TestTrue(TEXT("The header is back to the placeholder"), Header->GetLabel()->GetText().IsEmpty());

	UPrismSelectOption* Stranger = NewObject<UPrismSelectOption>(GetTransientPackage());
	Select->SetSelectedItem(Easy);
	AddExpectedError(TEXT("Result=NotAnItem"), EAutomationExpectedErrorFlags::Contains, 1);
	Select->SetSelectedItem(Stranger);
	TestTrue(TEXT("An object that is not an item cannot be selected"), Select->GetSelectedItem() == Easy);

	// Removing and replacing items keeps the selection honest.
	Select->RemoveItem(Easy);
	TestTrue(TEXT("Removing the selected item deselects it"), Select->GetItemCount() == 2 && Select->GetSelectedItem() == nullptr);
	Select->SetSelectedItem(Normal);
	Select->SetItems({ Normal, Hard, nullptr, Hard });
	TestEqual(TEXT("Set Items skips nulls and duplicates"), Select->GetItemCount(), 2);
	TestTrue(TEXT("An item still in the list stays selected"), Select->GetSelectedItem() == Normal);
	Select->SetItems({ Easy, Hard });
	TestNull(TEXT("An item no longer in the list is deselected"), Select->GetSelectedItem());

	// Search.
	Select->SetSearchText(FText::FromString(TEXT("HAR")));
	TestTrue(TEXT("Search ignores case"), Select->GetFilteredItems().Num() == 1 && Select->GetFilteredItems()[0] == Hard);
	Select->SetSearchText(FText::FromString(TEXT("zz")));
	TestEqual(TEXT("A search that matches nothing shows nothing"), Select->GetFilteredItems().Num(), 0);
	Select->SetSearchText(FText::GetEmpty());
	TestEqual(TEXT("An empty search shows all"), Select->GetFilteredItems().Num(), 2);

	// Multi selection.
	SetBoolProperty(Select, TEXT("bMultiSelect"), true);
	Select->ChooseItem(Hard);
	Select->ChooseItem(Easy);
	TestEqual(TEXT("With Multi Select, choosing adds"), Select->GetSelectedItems().Num(), 2);
	TestTrue(TEXT("The first selected is the selected item"), Select->GetSelectedItem() == Hard);
	TestEqual(TEXT("The header lists the choices in the order chosen"), Header->GetLabel()->GetText().ToString(), FString(TEXT("Hard, Easy")));
	Select->ChooseItem(Hard);
	TestTrue(TEXT("Choosing a selected item again removes it"), Select->GetSelectedItems().Num() == 1 && Select->IsItemSelected(Easy));
	Select->SetSelectedItem(Hard);
	TestTrue(TEXT("Set Selected Item leaves only that item, also with Multi Select"), Select->GetSelectedItems().Num() == 1 && Select->IsItemSelected(Hard));
	Select->ClearSelection();
	TestEqual(TEXT("Clear Selection empties it"), Select->GetSelectedItems().Num(), 0);

	Select->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSelectMenuTest, "PrismUI.Widgets.SelectMenu", PrismTests::Flags)
bool FPrismSelectMenuTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World) || !FSlateApplication::IsInitialized())
	{
		return false;
	}
	UPrismSelect* Select = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());
	if (!TestNotNull(TEXT("The select is created"), Select))
	{
		return false;
	}
	Select->TakeWidget();
	UPrismSelectOption* Easy = Select->AddOption(FText::FromString(TEXT("Easy")));
	UPrismSelectOption* Normal = Select->AddOption(FText::FromString(TEXT("Normal")));
	UPrismSelectOption* Hard = Select->AddOption(FText::FromString(TEXT("Hard")));

	// The dropdown is tested by itself: opening a menu anchor needs a window, which a headless run does not have.
	UPrismSelectMenu* Menu = CreateWidget<UPrismSelectMenu>(Select, UPrismSelectMenu::StaticClass());
	if (!TestTrue(TEXT("The dropdown is created with a list"), Menu && Menu->GetList()))
	{
		return false;
	}
	UPrismSelectList* List = Menu->GetList();
	Menu->Setup(Select, nullptr);
	TestTrue(TEXT("Without an Entry Class the built-in row is used"), List->GetEntryWidgetClass() == UPrismSelectEntry::StaticClass());
	TestTrue(TEXT("The list knows its select"), List->OwnerSelect.Get() == Select);

	// Opening and closing move focus, and a headless run has no local player to own it; the engine says so.
	AddExpectedError(TEXT("is not a valid local player so it can't focus on"), EAutomationExpectedErrorFlags::Contains, 0);

	const TSharedRef<SWidget> MenuSlate = Menu->TakeWidget();
	Menu->SetItems(Select->GetFilteredItems(), Select->GetEntryHeight(), 288.f);
	TestEqual(TEXT("The list shows the items"), List->GetNumItems(), 3);

	// In editor builds the engine replaces a list whose entry class is not a Blueprint with an error text.
	const TSharedPtr<SWidget> ListSlate = List->GetCachedWidget();
	TestTrue(TEXT("The built-in C++ row is accepted: the list is a list, not the engine's error text"), ListSlate.IsValid() && ListSlate->GetType() != FName(TEXT("STextBlock")));
	TestFalse(TEXT("The entry class is left as it was"), UPrismSelectEntry::StaticClass()->bCooked);

	Select->SetSelectedItem(Normal);
	Menu->PrepareForOpen(Select->GetSelectedItem());
	TestTrue(TEXT("Opening highlights the selected item"), List->GetSelectedItem() == Normal);

	PressKey(MenuSlate, EKeys::Down);
	TestTrue(TEXT("Down moves the highlight"), List->GetSelectedItem() == Hard);
	PressKey(MenuSlate, EKeys::Down);
	TestTrue(TEXT("It stops at the last row"), List->GetSelectedItem() == Hard);
	PressKey(MenuSlate, EKeys::Up);
	PressKey(MenuSlate, EKeys::Up);
	TestTrue(TEXT("Up moves it back to the first row"), List->GetSelectedItem() == Easy);

	// Tab moves the same highlight instead of moving focus to the rows and out of the dropdown.
	TestTrue(TEXT("Tab is handled, so focus does not move"), PressKey(MenuSlate, EKeys::Tab).IsEventHandled());
	TestTrue(TEXT("Tab moves the highlight down"), List->GetSelectedItem() == Normal);
	PressKey(MenuSlate, EKeys::Tab);
	TestTrue(TEXT("Tab reaches the last row"), List->GetSelectedItem() == Hard);
	PressKey(MenuSlate, EKeys::Tab);
	TestTrue(TEXT("Tab on the last row goes round to the first"), List->GetSelectedItem() == Easy);
	PressKey(MenuSlate, EKeys::Tab, /*bShiftDown*/ true);
	TestTrue(TEXT("Shift+Tab on the first row goes round to the last"), List->GetSelectedItem() == Hard);
	PressKey(MenuSlate, EKeys::Tab, /*bShiftDown*/ true);
	TestTrue(TEXT("Shift+Tab moves it up"), List->GetSelectedItem() == Normal);
	PressKey(MenuSlate, EKeys::Down);
	PressKey(MenuSlate, EKeys::Down);
	TestTrue(TEXT("The arrows still stop at the ends"), List->GetSelectedItem() == Hard);

	// The pointer moves the same highlight.
	Menu->HighlightItem(Easy);
	TestTrue(TEXT("Pointing at a row highlights it"), List->GetSelectedItem() == Easy);
	Menu->HighlightItem(nullptr);
	TestTrue(TEXT("Nothing to point at keeps the highlight"), List->GetSelectedItem() == Easy);
	Menu->HighlightUnderPointer(Normal, FVector2D(10.0, 10.0));
	TestTrue(TEXT("A pointer that comes to a row highlights it"), List->GetSelectedItem() == Normal);
	PressKey(MenuSlate, EKeys::Down);
	Menu->HighlightUnderPointer(Easy, FVector2D(10.0, 10.0));
	TestTrue(TEXT("Rows scrolled under a resting pointer by the keys leave the highlight"), List->GetSelectedItem() == Hard);
	Menu->HighlightUnderPointer(Easy, FVector2D(10.0, 12.0));
	TestTrue(TEXT("...until it moves"), List->GetSelectedItem() == Easy);
	Menu->HighlightUnderPointer(Normal, FVector2D(10.0, 12.0));
	TestTrue(TEXT("...and then the wheel moves it too"), List->GetSelectedItem() == Normal);
	Menu->HighlightItem(Easy);
	TestTrue(TEXT("Without a search field the list keeps focus"), Menu->GetKeyTarget() == List);
	TestTrue(TEXT("Moving the highlight does not choose"), Select->GetSelectedItem() == Normal);

	const FReply AcceptReply = PressKey(MenuSlate, EKeys::Enter);
	TestTrue(TEXT("Enter is handled"), AcceptReply.IsEventHandled());
	TestTrue(TEXT("Enter chooses the highlighted row"), Select->GetSelectedItem() == Easy);

	// A long list scrolls so the highlighted row is whole: 126 px of 36 px rows shows three and a half rows.
	TArray<UObject*> Long;
	for (int32 Index = 0; Index < 10; ++Index)
	{
		Long.Add(NewObject<UPrismSelectOption>(GetTransientPackage()));
	}
	Menu->SetItems(Long, 36.f, 126.f);
	Menu->HighlightItem(Long[0]);
	List->SetScrollOffset(0.f);
	for (int32 Press = 0; Press < 3; ++Press)
	{
		PressKey(MenuSlate, EKeys::Down);
	}
	TestTrue(TEXT("Down to the half-shown fourth row"), List->GetSelectedItem() == Long[3]);
	TestEqual(TEXT("...scrolls half a row, so it is whole"), List->GetScrollOffset(), 0.5f, 0.001f);
	for (int32 Press = 0; Press < 6; ++Press)
	{
		PressKey(MenuSlate, EKeys::Down);
	}
	TestEqual(TEXT("The last row scrolls to the end of the list"), List->GetScrollOffset(), 6.5f, 0.001f);
	PressKey(MenuSlate, EKeys::Tab);
	TestTrue(TEXT("Tab goes round to the first row"), List->GetSelectedItem() == Long[0]);
	TestEqual(TEXT("...and scrolls back to the top"), List->GetScrollOffset(), 0.f, 0.001f);
	PressKey(MenuSlate, EKeys::Tab, /*bShiftDown*/ true);
	TestEqual(TEXT("Shift+Tab goes round to the last row and scrolls to it"), List->GetScrollOffset(), 6.5f, 0.001f);
	PressKey(MenuSlate, EKeys::Up);
	TestEqual(TEXT("A row already whole does not scroll"), List->GetScrollOffset(), 6.5f, 0.001f);
	for (int32 Press = 0; Press < 3; ++Press)
	{
		PressKey(MenuSlate, EKeys::Up);
	}
	TestEqual(TEXT("Up past the top edge scrolls to the row"), List->GetScrollOffset(), 5.f, 0.001f);

	// Narrowing the list keeps the highlight on its item, or moves it to the first one left.
	Menu->SetItems({ Easy, Hard }, Select->GetEntryHeight(), 288.f);
	TestTrue(TEXT("The highlighted item is still there, so it stays"), List->GetSelectedItem() == Easy);
	Menu->SetItems({ Hard }, Select->GetEntryHeight(), 288.f);
	TestTrue(TEXT("The highlighted item went, so the first one is highlighted"), List->GetSelectedItem() == Hard);
	Menu->SetItems({}, Select->GetEntryHeight(), 288.f);
	TestNull(TEXT("An empty list highlights nothing"), List->GetSelectedItem());

	TestTrue(TEXT("Escape is handled"), PressKey(MenuSlate, EKeys::Escape).IsEventHandled());
	TestFalse(TEXT("Other keys go on to the search field and the list"), PressKey(MenuSlate, EKeys::A).IsEventHandled());

	Menu->ReleaseSlateResources(true);
	Select->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSelectEntryTest, "PrismUI.Widgets.SelectEntry", PrismTests::Flags)
bool FPrismSelectEntryTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	UPrismSelectEntry* Entry = CreateWidget<UPrismSelectEntry>(World, UPrismSelectEntry::StaticClass());
	if (!TestTrue(TEXT("The built-in row is created without a Blueprint and has a label"), Entry && Entry->GetLabel()))
	{
		return false;
	}
	Entry->TakeWidget();
	TestNull(TEXT("A row outside a list belongs to no select"), UPrismSelect::FindSelectForEntry(Entry));
	TestNull(TEXT("Null has no select"), UPrismSelect::FindSelectForEntry(nullptr));
	Entry->RefreshFromSelect();
	TestTrue(TEXT("Without a select the row is empty, not broken"), Entry->GetLabel()->GetText().IsEmpty());
	TestEqual(TEXT("Without a select the row takes the default look"), Entry->GetLabel()->GetTypography(), FPrismSelectLook().EntryTypography);
	Entry->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSelectStyleTest, "PrismUI.Widgets.SelectStyle", PrismTests::Flags)
bool FPrismSelectStyleTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	UPrismSelect* Select = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());
	if (!TestNotNull(TEXT("The select is created"), Select))
	{
		return false;
	}
	Select->TakeWidget();
	UPrismText* HeaderLabel = Select->GetHeader() ? Select->GetHeader()->GetLabel() : nullptr;
	if (!TestNotNull(TEXT("The header has a label"), HeaderLabel))
	{
		return false;
	}
	const FName DefaultTypography = FPrismSelectLook().HeaderTypography;
	TestEqual(TEXT("The header starts with the default look"), HeaderLabel->GetTypography(), DefaultTypography);

	// The select's own look.
	FPrismSelectLook OwnLook;
	OwnLook.HeaderTypography = TEXT("Body.Large");
	Select->SetLook(OwnLook);
	TestEqual(TEXT("Set Look reaches the header"), HeaderLabel->GetTypography(), FName(TEXT("Body.Large")));

	// A style asset wins over the own look, and clearing it brings the own look back.
	UPrismSelectStyle* Style = NewObject<UPrismSelectStyle>(GetTransientPackage());
	Style->Look.HeaderTypography = TEXT("Label.Small");
	Select->SetStyle(Style);
	TestEqual(TEXT("The style asset is used instead of the own look"), HeaderLabel->GetTypography(), FName(TEXT("Label.Small")));
	TestEqual(TEXT("The effective look is the style's"), Select->GetEffectiveLook().HeaderTypography, FName(TEXT("Label.Small")));
	Select->SetStyle(nullptr);
	TestEqual(TEXT("Without a style the own look is back"), HeaderLabel->GetTypography(), FName(TEXT("Body.Large")));

	// The dropdown takes the select's look when it joins the select.
	UPrismSelectMenu* Menu = CreateWidget<UPrismSelectMenu>(Select, UPrismSelectMenu::StaticClass());
	if (TestNotNull(TEXT("A dropdown can be made for the select"), Menu))
	{
		Menu->Setup(Select, nullptr);
		TestNotNull(TEXT("The dropdown still has its list after taking the look"), Menu->GetList());

		// The list's scroll bar is a Prism one, and the look's Scroll Style designs it.
		// Held, as the Slate widget of a user widget nothing holds is released at once, and the list's with it.
		const TSharedRef<SWidget> MenuSlate = Menu->TakeWidget();
		const TSharedPtr<SPrismScrollBar> ListBar = Menu->GetList() ? Menu->GetList()->GetPrismScrollBar() : nullptr;
		if (TestTrue(TEXT("The dropdown's list has a Prism scroll bar"), ListBar.IsValid()))
		{
			TestTrue(TEXT("...shown only while the rows do not all fit"), ListBar->GetLayout().Visibility == EPrismScrollBarVisibility::WhenNeeded);
			UPrismScrollStyle* ScrollStyle = NewObject<UPrismScrollStyle>(GetTransientPackage());
			ScrollStyle->Look.Thickness = FPrismScalar(12.f);
			ScrollStyle->Look.HoverThickness = FPrismScalar(0.f);
			FPrismSelectLook WithScroll;
			WithScroll.ScrollStyle = ScrollStyle;
			Menu->ApplyLook(WithScroll);
			TestEqual(TEXT("A Scroll Style on the look reaches the list's bar"), ListBar->GetLayout().Thickness, 12.f, 0.001f);
			Menu->ApplyLook(FPrismSelectLook());
			TestEqual(TEXT("Without one, the Prism Scroll Style's defaults"), ListBar->GetLayout().Thickness,
				GetDefault<UPrismScrollStyle>()->Look.Thickness.Resolve(FPrismThemeRegistry::ResolveTheme(Menu->GetList())), 0.001f);
		}
		Menu->ReleaseSlateResources(true);
	}

	// A theme set on the select reaches its header and the widgets inside it.
	const UPrismTheme* Surrounding = FPrismThemeRegistry::ResolveTheme(HeaderLabel);
	UPrismTheme* Override = NewObject<UPrismTheme>(GetTransientPackage());
	Select->SetThemeOverride(Override);
	TestTrue(TEXT("The select reports its override"), Select->GetThemeOverride() == Override);
	TestTrue(TEXT("The header's label resolves the select's theme"), FPrismThemeRegistry::ResolveTheme(HeaderLabel) == Override);
	Select->SetThemeOverride(nullptr);
	TestTrue(TEXT("Clearing the override follows the surrounding theme again"), FPrismThemeRegistry::ResolveTheme(HeaderLabel) == Surrounding);

	// An icon of the theme in place of the arrow, turned over while the dropdown is open.
	UPrismSelectHeader* Header = Select->GetHeader();
	const auto IsShown = [](const UWidget* Widget) { return Widget && Widget->GetVisibility() != ESlateVisibility::Collapsed; };
	TestTrue(TEXT("Without an Arrow Icon, the built-in arrow"), IsShown(Header->GetArrow()) && !IsShown(Header->GetArrowIcon()));
	UPrismTheme* IconTheme = NewObject<UPrismTheme>(GetTransientPackage());
	IconTheme->Parent = UPrismTheme::GetBuiltInTheme();
	IconTheme->Icons.Add(TEXT("Triangle"), TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/PrismUI/Textures/T_PrismNoise.T_PrismNoise"))));
	Select->SetThemeOverride(IconTheme);
	const TSharedRef<SWidget> SelectSlate = Select->TakeWidget();
	OwnLook.ArrowIcon = TEXT("Triangle");
	Select->SetLook(OwnLook);
	TestTrue(TEXT("With one, the icon in its place"), !IsShown(Header->GetArrow()) && IsShown(Header->GetArrowIcon()) && Header->GetArrowIcon()->GetIcon() == TEXT("Triangle"));
	Header->SetOpen(true);
	Header->AdvanceArrowTurn(0.03f);
	const float OnTheWay = Header->GetArrowIcon()->GetRenderTransformAngle();
	TestTrue(TEXT("Opening turns it over time"), OnTheWay > 0.f && OnTheWay < 180.f);
	Header->AdvanceArrowTurn(5.f);
	TestEqual(TEXT("...upside down"), Header->GetArrowIcon()->GetRenderTransformAngle(), 180.f);
	Header->SetOpen(false);
	Header->AdvanceArrowTurn(5.f);
	TestEqual(TEXT("Closed, it points down again"), Header->GetArrowIcon()->GetRenderTransformAngle(), 0.f);
	OwnLook.bTurnArrowIcon = false;
	Select->SetLook(OwnLook);
	Header->SetOpen(true);
	TestEqual(TEXT("Turn Arrow Icon off: it stays"), Header->GetArrowIcon()->GetRenderTransformAngle(), 0.f);
	Header->SetOpen(false);
	OwnLook.ArrowIcon = NAME_None;
	Select->SetLook(OwnLook);
	TestTrue(TEXT("The icon taken out: the built-in arrow again"), IsShown(Header->GetArrow()) && !IsShown(Header->GetArrowIcon()));
	Select->SetThemeOverride(nullptr);

	// What an option's tooltip says.
	UPrismSelect* WithTips = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());
	const auto SetTexts = [WithTips](const TCHAR* Name, const TArray<FText>& Texts) { *FindFProperty<FArrayProperty>(UPrismSelect::StaticClass(), Name)->ContainerPtrToValuePtr<TArray<FText>>(WithTips) = Texts; };
	SetTexts(TEXT("DefaultOptions"), { INVTEXT("Low"), INVTEXT("High") });
	SetTexts(TEXT("DefaultOptionTooltips"), { INVTEXT("Fastest") });
	WithTips->TakeWidget();
	TestEqual(TEXT("A default option takes the tooltip at its position"), WithTips->GetItemTooltip(WithTips->GetItemAt(0)).Body.ToString(), FString(TEXT("Fastest")));
	TestTrue(TEXT("...one without has none"), WithTips->GetItemTooltip(WithTips->GetItemAt(1)).IsEmpty() && WithTips->GetItemTooltip(nullptr).IsEmpty());
	WithTips->ReleaseSlateResources(true);

	// Disabled: the header is a button of its own, and has to show it.
	const auto ShowsDisabled = [Select]() { return EnumHasAnyFlags(Select->GetHeader()->GetStateFlags(), EPrismWidgetState::Disabled); };
	const auto HasColor = [HeaderLabel, Surrounding](const TCHAR* Token) { return PrismTests::NearlyEqual(HeaderLabel->GetColorAndOpacity().GetSpecifiedColor(), Surrounding->GetColor(Token)); };
	TestFalse(TEXT("Enabled, the header does not look disabled"), ShowsDisabled());
	TestTrue(TEXT("...and the placeholder has its own colour"), HasColor(TEXT("Text.Secondary")));
	Select->SetIsEnabled(false);
	TestTrue(TEXT("Disabled, the header shows the look's Disabled state"), ShowsDisabled());
	TestFalse(TEXT("...its placeholder too, in place of its own colour"), HasColor(TEXT("Text.Secondary")));
	TestFalse(TEXT("...and takes no clicks"), Select->GetHeader()->IsInteractionEnabled());
	Select->SetIsEnabled(true);
	TestFalse(TEXT("Enabled again, it looks and works as before"), ShowsDisabled() || !Select->GetHeader()->IsInteractionEnabled());

	// Is Enabled turned off in the designer: no setter runs, only the synchronisation.
	UPrismSelect* DesignedOff = CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass());
	FindFProperty<FBoolProperty>(UWidget::StaticClass(), TEXT("bIsEnabled"))->SetPropertyValue_InContainer(DesignedOff, false);
	DesignedOff->TakeWidget();
	TestTrue(TEXT("Turned off in the designer, the header shows it from the start"), EnumHasAnyFlags(DesignedOff->GetHeader()->GetStateFlags(), EPrismWidgetState::Disabled));
	DesignedOff->ReleaseSlateResources(true);

	Select->ReleaseSlateResources(true);
	return true;
}

// Focus given to the select, as a screen gives it to its Desired Focus, and the keys that move it on.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSelectFocusTest, "PrismUI.Widgets.SelectFocus", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismSelectFocusTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the widgets in"), World))
	{
		return false;
	}
	TStrongObjectPtr<UPrismSelect> Select(CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass()));
	TStrongObjectPtr<UPrismButton> Above(CreateWidget<UPrismButton>(World, UPrismButton::StaticClass()));
	TStrongObjectPtr<UPrismButton> Below(CreateWidget<UPrismButton>(World, UPrismButton::StaticClass()));
	Select->AddOption(INVTEXT("Easy"));

	FSlateApplication& App = FSlateApplication::Get();
	const TSharedRef<SWindow> Window = SNew(SWindow).AutoCenter(EAutoCenter::None).ScreenPosition(FVector2D(100.0, 100.0)).ClientSize(FVector2D(400.0, 400.0)).FocusWhenFirstShown(false)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight() [ Above->TakeWidget() ]
		+ SVerticalBox::Slot().AutoHeight() [ Select->TakeWidget() ]
		+ SVerticalBox::Slot().AutoHeight() [ Below->TakeWidget() ]
	];
	App.AddWindow(Window);
	App.Tick();

	const auto Focused = [&App]() { return App.GetUserFocusedWidget(0); };
	const auto IsIn = [&Focused](const UWidget* Widget)
	{
		return Focused().IsValid() && Widget->HasFocusedDescendants() && Focused()->GetType() == TEXT("SCommonButton");
	};
	const auto Press = [&App](const FKey& Key, bool bShift = false)
	{
		const FModifierKeysState Modifiers(bShift, false, false, false, false, false, false, false, false);
		App.ProcessKeyDownEvent(FKeyEvent(Key, Modifiers, 0, false, 0, 0));
		App.ProcessKeyUpEvent(FKeyEvent(Key, Modifiers, 0, false, 0, 0));
		App.Tick();
	};

	TestTrue(TEXT("The select takes focus, so CommonUI accepts it as a Desired Focus"), Select->SupportsKeyboardFocus());
	App.SetUserFocus(0, Select->GetCachedWidget(), EFocusCause::SetDirectly);
	TestTrue(TEXT("Focus given to the select is on its header"), IsIn(Select->GetHeader()));

	Press(EKeys::Down);
	TestTrue(TEXT("Down leaves it for the widget below"), IsIn(Below.Get()));
	Press(EKeys::Up);
	TestTrue(TEXT("Up comes back to the header"), IsIn(Select->GetHeader()));
	Press(EKeys::Up);
	TestTrue(TEXT("Up leaves it for the widget above, in one press"), IsIn(Above.Get()));
	Press(EKeys::Tab);
	TestTrue(TEXT("Tab comes to the header"), IsIn(Select->GetHeader()));
	Press(EKeys::Tab);
	TestTrue(TEXT("Tab goes on, in one press"), IsIn(Below.Get()));
	Press(EKeys::Tab, /*bShift*/ true);
	TestTrue(TEXT("Shift+Tab comes back"), IsIn(Select->GetHeader()));
	Press(EKeys::Tab, /*bShift*/ true);
	TestTrue(TEXT("Shift+Tab leaves it too"), IsIn(Above.Get()));

	App.ClearUserFocus(0);
	App.RequestDestroyWindow(Window);
	App.Tick();
	return true;
}

// The dropdown opens in a window of its own here, off screen, so this one runs with -Render only.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSelectHeaderClickTest, "PrismUI.Widgets.SelectHeaderClick", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismSelectHeaderClickTest::RunTest(const FString& Parameters)
{
	using namespace PrismSelectTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the select in"), World))
	{
		return false;
	}
	// Opening and closing move focus, and there is no local player to own it; the engine says so.
	AddExpectedError(TEXT("is not a valid local player so it can't focus on"), EAutomationExpectedErrorFlags::Contains, 0);
	TStrongObjectPtr<UPrismSelect> Select(CreateWidget<UPrismSelect>(World, UPrismSelect::StaticClass()));
	Select->AddOption(INVTEXT("Easy"));
	Select->AddOption(INVTEXT("Hard"));

	FSlateApplication& App = FSlateApplication::Get();
	const TSharedRef<SWindow> Window = SNew(SWindow).AutoCenter(EAutoCenter::None).ScreenPosition(FVector2D(100.0, 100.0)).ClientSize(FVector2D(400.0, 400.0)).FocusWhenFirstShown(false)
	[
		SNew(SBox).VAlign(VAlign_Top) [ Select->TakeWidget() ]
	];
	App.AddWindow(Window);
	App.Tick();

	const auto MouseEvent = [&Select](bool bDown, const FKey& Button)
	{
		const FVector2f Position(Select->GetHeader()->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
		return FPointerEvent(0u, FSlateApplication::CursorPointerIndex, Position, Position, bDown ? TSet<FKey>({ EKeys::LeftMouseButton }) : TSet<FKey>(), Button, 0.f, FModifierKeysState());
	};
	const auto PointAtHeader = [&App, &MouseEvent]()
	{
		// Slate asks where the cursor is on every tick, and a button it is not on takes no click.
		const FPointerEvent Move = MouseEvent(false, EKeys::Invalid);
		App.SetCursorPos(FVector2D(Move.GetScreenSpacePosition()));
		App.ProcessMouseMoveEvent(Move);
	};
	// The release comes some frames after the press, as a hand's does.
	const auto Click = [&App, &MouseEvent, &PointAtHeader]()
	{
		PointAtHeader();
		App.ProcessMouseButtonDownEvent(nullptr, MouseEvent(true, EKeys::LeftMouseButton));
		App.Tick();
		App.Tick();
		App.ProcessMouseButtonUpEvent(MouseEvent(false, EKeys::LeftMouseButton));
		App.Tick();
	};
	const FVector2D CursorBefore = App.GetCursorPos();
	// A new window does not always take the pointer in its first frame, and a press before that goes nowhere.
	constexpr int32 MaxFramesToWait = 30;
	PointAtHeader();
	for (int32 Frame = 0; Frame < MaxFramesToWait && !Select->GetHeader()->IsHovered(); ++Frame)
	{
		App.Tick();
	}
	TestTrue(TEXT("The pointer is on the header"), Select->GetHeader()->IsHovered());
	Click();
	TestTrue(TEXT("A click on the header opens the dropdown"), Select->IsOpen());
	Click();
	TestFalse(TEXT("A second click closes it, and does not open it again"), Select->IsOpen());
	Click();
	TestTrue(TEXT("A third click opens it"), Select->IsOpen());
	Select->Close();
	App.Tick();
	Click();
	TestTrue(TEXT("Closed by code, the next click opens it"), Select->IsOpen());

	Select->Close();
	App.RequestDestroyWindow(Window);
	App.SetCursorPos(CursorBefore);
	App.Tick();
	return true;
}

#endif
