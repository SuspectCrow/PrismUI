#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TileView.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "Slate/SPrismScrollBar.h"
#include "Slate/SPrismScrollFrame.h"
#include "Slate/SPrismTableViews.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTestListEntry.h"
#include "UObject/Package.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismSelectParts.h"
#include "Widgets/PrismTileView.h"
#include "Widgets/Views/STableViewBase.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismListViewTestsPrivate
{
	constexpr int32 NumItems = 20;
	const FVector2f ViewSize(200.f, 100.f);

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

	/** The engine has no setter for a list's entry class: a designer picks it in the Details panel. */
	void SetEntryClass(UListViewBase& List, UClass* EntryClass)
	{
		if (FClassProperty* Property = FindFProperty<FClassProperty>(UListViewBase::StaticClass(), TEXT("EntryWidgetClass")))
		{
			Property->SetObjectPropertyValue_InContainer(&List, EntryClass);
		}
	}

	/** A Prism List View of Prism Button rows, inside a user widget so it can make them. */
	template <typename ListType>
	ListType* MakeList(UWorld* World)
	{
		UPrismTestListHost* Host = CreateWidget<UPrismTestListHost>(World, UPrismTestListHost::StaticClass());
		if (!Host || !Host->WidgetTree)
		{
			return nullptr;
		}
		ListType* List = Host->WidgetTree->ConstructWidget<ListType>(ListType::StaticClass(), TEXT("List"));
		Host->WidgetTree->RootWidget = List;
		SetEntryClass(*List, UPrismTestListEntry::StaticClass());
		return List;
	}

	/** Items for a list: any object will do. */
	TArray<UObject*> MakeItems(int32 Count)
	{
		TArray<UObject*> Items;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Items.Add(NewObject<UPrismSelectOption>(GetTransientPackage()));
		}
		return Items;
	}

	/** Lets the table view make rows for a view of the given size and hand its state to the bar. */
	void TickView(SWidget& View, FVector2f Size = ViewSize)
	{
		const FGeometry Geometry = FGeometry::MakeRoot(Size, FSlateLayoutTransform());
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			View.SlatePrepass(1.f);
			View.Tick(Geometry, 0.0, 0.016f);
		}
	}

	FAnalogInputEvent Stick(FKey Axis, float Value)
	{
		return FAnalogInputEvent(Axis, FModifierKeysState(), 0, false, 0, 0, Value);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismListViewWidgetTest, "PrismUI.Widgets.ListView", PrismTests::Flags)
bool FPrismListViewWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismListViewTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the entries in"), World))
	{
		return false;
	}
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();
	TGuardValue<bool> AcceptCppEntry(UPrismTestListEntry::StaticClass()->bCooked, true);

	UPrismListView* List = MakeList<UPrismListView>(World);
	if (!TestNotNull(TEXT("The list is created"), List))
	{
		return false;
	}
	const TArray<UObject*> Items = MakeItems(NumItems);
	List->SetListItems(Items);
	{
		const TSharedRef<SWidget> Slate = List->TakeWidget();
		const TSharedPtr<SPrismScrollFrame> Frame = List->GetScrollFrame();
		const TSharedPtr<SPrismScrollBar> Bar = List->GetPrismScrollBar();
		if (!TestTrue(TEXT("The list has a Prism frame and bar"), Frame.IsValid() && Bar.IsValid() && Frame->GetScrollBar() == Bar))
		{
			return false;
		}
		TestTrue(TEXT("The list is the table view itself: the frame is inside it"), Slate->GetType() != FName(TEXT("STextBlock")) && &Slate.Get() != Frame.Get());
		TestEqual(TEXT("The list registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);

		const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(List);
		const FPrismShapeDesc& ThumbShape = Bar->GetThumbState().Shape;
		TestTrue(TEXT("The thumb is the theme's Border.Strong"), ThumbShape.Fills.Num() == 1 && PrismTests::NearlyEqual(ThumbShape.Fills[0].Color, Theme->GetColor(TEXT("Border.Strong"))));

		TickView(*Slate);
		TestTrue(TEXT("Twenty rows in a 100 tall view need the bar"), Bar->IsNeeded());
		TestTrue(TEXT("...whose thumb is the visible share"), Bar->ThumbSizeFraction() > 0.f && Bar->ThumbSizeFraction() < 0.5f);
		TestNotNull(TEXT("Rows are made for what is visible"), List->GetEntryWidgetFromItem(Items[0]));
		TestNull(TEXT("...and not for the rest"), List->GetEntryWidgetFromItem(Items[NumItems - 1]));

		// The edge strips and the bar come from the same look as on the Prism Scroll Box.
		const TSharedPtr<SPrismScrollEdges> Edges = Frame->GetEdges();
		TestTrue(TEXT("Edge strips are on by default"), Edges->AreEdgesShown());
		TestEqual(TEXT("...24 deep"), Edges->GetEdgeSize(), 24.f, 0.001f);
		List->SetShowEdgeShadows(false);
		TestFalse(TEXT("Edge Shadows off draws none"), Edges->AreEdgesShown());

		UPrismScrollStyle* Style = NewObject<UPrismScrollStyle>(GetTransientPackage());
		Style->Look.Thickness = FPrismScalar(12.f);
		Style->Look.HoverThickness = FPrismScalar(0.f);
		List->SetStyle(Style);
		TestEqual(TEXT("A style asset takes over"), Bar->GetLayout().Thickness, 12.f, 0.001f);
		List->SynchronizeProperties();
		TestEqual(TEXT("...and survives a sync"), Bar->GetLayout().Thickness, 12.f, 0.001f);

		// Beside makes room for the bar next to the rows; Overlay puts it over them.
		List->SetBarPlacement(EPrismScrollBarPlacement::Overlay);
		TestEqual(TEXT("Overlay is handed to the frame"), Frame->GetPlacement(), EPrismScrollBarPlacement::Overlay);
		Slate->SlatePrepass(1.f);
		const float OverlayWidth = static_cast<float>(Slate->GetDesiredSize().X);
		List->SetBarPlacement(EPrismScrollBarPlacement::Beside);
		Slate->SlatePrepass(1.f);
		TestEqual(TEXT("Beside adds the gap (4) and the bar to the width"), static_cast<float>(Slate->GetDesiredSize().X), OverlayWidth + 4.f + Bar->GetLayout().GetCrossSize(Orient_Vertical), 0.01f);

		// The right stick moves the view, in Slate units, and stops at both ends.
		const FGeometry Geometry = FGeometry::MakeRoot(ViewSize, FSlateLayoutTransform());
		const TSharedRef<STableViewBase> Table = StaticCastSharedRef<STableViewBase>(Slate);
		TestTrue(TEXT("The right stick is taken"), Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f)).IsEventHandled());
		Frame->AdvanceStick(0.05f);
		const float AfterSixty = Table->GetScrollOffset();
		TestTrue(TEXT("Down on the stick scrolls towards the end"), AfterSixty > 0.f);
		Frame->AdvanceStick(0.05f);
		TestEqual(TEXT("...at a steady speed: twice the time, twice as far"), Table->GetScrollOffset(), AfterSixty * 2.f, 0.01f);
		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, 1.f));
		Frame->AdvanceStick(10.f);
		TestEqual(TEXT("Up scrolls back and stops at the start"), Table->GetScrollOffset(), 0.f, 0.001f);
		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f));
		Frame->AdvanceStick(10.f);
		TickView(*Slate);
		TestTrue(TEXT("Down for long stops at the end"), Table->GetScrollOffset() < static_cast<float>(NumItems));
		TestNotNull(TEXT("...with the last row shown"), List->GetEntryWidgetFromItem(Items[NumItems - 1]));
		TestTrue(TEXT("The edge strips' distances follow the rows"), FMath::IsNearlyZero(Bar->DistanceFromBottom(), 0.001f));
	}
	List->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the list"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismListViewButtonRowsTest, "PrismUI.Widgets.ListViewButtonRows", PrismTests::Flags)
bool FPrismListViewButtonRowsTest::RunTest(const FString& Parameters)
{
	using namespace PrismListViewTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the entries in"), World))
	{
		return false;
	}
	TGuardValue<bool> AcceptCppEntry(UPrismTestListEntry::StaticClass()->bCooked, true);

	UPrismListView* List = MakeList<UPrismListView>(World);
	if (!TestNotNull(TEXT("The list is created"), List))
	{
		return false;
	}
	List->SetSelectionMode(ESelectionMode::Single);
	const TArray<UObject*> Items = MakeItems(3);
	List->SetListItems(Items);
	{
		const TSharedRef<SWidget> Slate = List->TakeWidget();
		TickView(*Slate, FVector2f(200.f, 400.f));
		UPrismTestListEntry* First = Cast<UPrismTestListEntry>(List->GetEntryWidgetFromItem(Items[0]));
		UPrismTestListEntry* Second = Cast<UPrismTestListEntry>(List->GetEntryWidgetFromItem(Items[1]));
		if (!TestTrue(TEXT("Each item gets a Prism Button row"), First && Second))
		{
			return false;
		}

		// CommonUI makes a button row selectable in a selecting list; selecting the button (as a click or the
		// gamepad's accept does) selects its item in the list.
		Second->SetIsSelected(true);
		TestTrue(TEXT("The button's selection is the list's selection"), List->GetSelectedItem() == Items[1]);
		First->SetIsSelected(true);
		TestTrue(TEXT("Another button takes the selection over"), List->GetSelectedItem() == Items[0]);
	}
	List->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileViewWidgetTest, "PrismUI.Widgets.TileView", PrismTests::Flags)
bool FPrismTileViewWidgetTest::RunTest(const FString& Parameters)
{
	using namespace PrismListViewTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the entries in"), World))
	{
		return false;
	}
	const int32 RegisteredBefore = FPrismThemeRegistry::GetNumRegisteredWidgets();
	TGuardValue<bool> AcceptCppEntry(UPrismTestListEntry::StaticClass()->bCooked, true);

	// Tiles 100 wide in a 200 wide view: two to a line, ten lines, two of them visible.
	UPrismTileView* Tiles = MakeList<UPrismTileView>(World);
	if (!TestNotNull(TEXT("The tile view is created"), Tiles))
	{
		return false;
	}
	Tiles->SetEntryWidth(100.f);
	Tiles->SetEntryHeight(50.f);
	Tiles->SetSelectionMode(ESelectionMode::Single);
	const TArray<UObject*> Items = MakeItems(NumItems);
	Tiles->SetListItems(Items);
	{
		const TSharedRef<SWidget> Slate = Tiles->TakeWidget();
		const TSharedPtr<SPrismScrollFrame> Frame = Tiles->GetScrollFrame();
		const TSharedPtr<SPrismScrollBar> Bar = Tiles->GetPrismScrollBar();
		if (!TestTrue(TEXT("The tile view has a Prism frame and bar"), Frame.IsValid() && Bar.IsValid() && Frame->GetScrollBar() == Bar))
		{
			return false;
		}
		TestEqual(TEXT("The tile view registers for theme changes"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore + 1);

		// The bar is beside the tiles, so they get the view's width less the bar; make the view wide enough for two.
		const FVector2f Size(200.f + 4.f + Bar->GetLayout().GetCrossSize(Orient_Vertical), 100.f);
		TickView(*Slate, Size);
		TestTrue(TEXT("Ten lines in a 100 tall view need the bar"), Bar->IsNeeded());
		TestEqual(TEXT("...whose thumb shows two lines of ten"), Bar->ThumbSizeFraction(), 0.2f, 0.01f);
		TestNotNull(TEXT("Tiles are made for what is visible"), Tiles->GetEntryWidgetFromItem(Items[3]));
		TestNull(TEXT("...and not for the rest"), Tiles->GetEntryWidgetFromItem(Items[NumItems - 1]));
		TestTrue(TEXT("Edge strips are on by default"), Frame->GetEdges()->AreEdgesShown());

		UPrismScrollStyle* Style = NewObject<UPrismScrollStyle>(GetTransientPackage());
		Style->Look.Thickness = FPrismScalar(12.f);
		Tiles->SetStyle(Style);
		TestEqual(TEXT("A style asset takes over"), Bar->GetLayout().Thickness, 12.f, 0.001f);

		const FGeometry Geometry = FGeometry::MakeRoot(Size, FSlateLayoutTransform());
		const TSharedRef<STableViewBase> Table = StaticCastSharedRef<STableViewBase>(Slate);
		TestTrue(TEXT("The right stick is taken"), Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f)).IsEventHandled());
		Frame->AdvanceStick(10.f);
		TickView(*Slate, Size);
		TestTrue(TEXT("Down for long scrolls to the end"), Table->GetScrollOffset() > 0.f);
		TestNotNull(TEXT("...with the last tile shown"), Tiles->GetEntryWidgetFromItem(Items[NumItems - 1]));
		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, 1.f));
		Frame->AdvanceStick(10.f);
		TestEqual(TEXT("Up scrolls back and stops at the start"), Table->GetScrollOffset(), 0.f, 0.001f);
		TickView(*Slate, Size);

		UPrismTestListEntry* First = Cast<UPrismTestListEntry>(Tiles->GetEntryWidgetFromItem(Items[0]));
		if (TestNotNull(TEXT("A Prism Button tile"), First))
		{
			First->SetIsSelected(true);
			TestTrue(TEXT("Selecting a tile's button selects its item"), Tiles->GetSelectedItem() == Items[0]);
		}
	}
	Tiles->ReleaseSlateResources(true);
	TestEqual(TEXT("Releasing Slate resources unregisters the tile view"), FPrismThemeRegistry::GetNumRegisteredWidgets(), RegisteredBefore);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismListViewNavigationTest, "PrismUI.Widgets.ListViewNavigation", PrismTests::Flags)
bool FPrismListViewNavigationTest::RunTest(const FString& Parameters)
{
	using namespace PrismListViewTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the entries in"), World))
	{
		return false;
	}
	const FBoolProperty* SelectOnNavigation = FindFProperty<FBoolProperty>(UListViewBase::StaticClass(), TEXT("bSelectItemOnNavigation"));
	const FBoolProperty* WrapHorizontal = FindFProperty<FBoolProperty>(UTileView::StaticClass(), TEXT("bWrapHorizontalNavigation"));
	if (!TestTrue(TEXT("The engine still has Select Item On Navigation and Wrap Horizontal Navigation"), SelectOnNavigation && WrapHorizontal))
	{
		return false;
	}
	const auto Get = [](const FBoolProperty* Property, const UClass* Class)
	{
		return Property->GetPropertyValue_InContainer(Class->GetDefaultObject());
	};
	TestFalse(TEXT("List View: moving does not select"), Get(SelectOnNavigation, UPrismListView::StaticClass()));
	TestFalse(TEXT("Tile View: moving does not select"), Get(SelectOnNavigation, UPrismTileView::StaticClass()));
	TestTrue(TEXT("Tile View: left and right go on across lines"), Get(WrapHorizontal, UPrismTileView::StaticClass()));
	TestTrue(TEXT("Select's list: moving the highlight still selects, as before"), Get(SelectOnNavigation, UPrismSelectList::StaticClass()));
	const FBoolProperty* ReturnFocus = FindFProperty<FBoolProperty>(UListView::StaticClass(), TEXT("bReturnFocusToSelection"));
	if (TestNotNull(TEXT("The engine still has Return Focus To Selection"), ReturnFocus))
	{
		TestTrue(TEXT("List View: the focus comes back to the chosen row"), Get(ReturnFocus, UPrismListView::StaticClass()));
		TestTrue(TEXT("Tile View: the focus comes back to the chosen tile"), Get(ReturnFocus, UPrismTileView::StaticClass()));
	}

	TGuardValue<bool> AcceptCppEntry(UPrismTestListEntry::StaticClass()->bCooked, true);
	const FFocusEvent ByNavigation(EFocusCause::Navigation, 0);
	const TArray<UObject*> Items = MakeItems(6);
	const auto FocusSelects = [&](UListView* View)
	{
		const TSharedRef<SWidget> Slate = View->TakeWidget();
		TickView(*Slate, FVector2f(400.f, 300.f));
		Slate->OnFocusReceived(FGeometry(), ByNavigation);
		const bool bSelected = View->GetNumItemsSelected() > 0;
		static_cast<UWidget*>(View)->ReleaseSlateResources(true);
		return bSelected;
	};

	UPrismListView* List = MakeList<UPrismListView>(World);
	UPrismTileView* Tiles = MakeList<UPrismTileView>(World);
	UPrismTileView* SelectingTiles = MakeList<UPrismTileView>(World);
	if (!TestTrue(TEXT("The views are created"), List && Tiles && SelectingTiles))
	{
		return false;
	}
	List->SetListItems(Items);
	Tiles->SetListItems(Items);
	SelectingTiles->SetListItems(Items);
	SelectOnNavigation->SetPropertyValue_InContainer(SelectingTiles, true);

	TestFalse(TEXT("Gamepad focus entering the list selects nothing"), FocusSelects(List));
	TestFalse(TEXT("...nor entering the tile view"), FocusSelects(Tiles));
	// Moving the focus needs a window, but the view first scrolls to where it will go: to a chosen item that is out of view.
	const TArray<UObject*> ManyItems = MakeItems(NumItems);
	const auto FocusGoesToChosen = [&](const TCHAR* Kind, UListView* View)
	{
		View->SetSelectionMode(ESelectionMode::Single);
		View->SetListItems(ManyItems);
		const TSharedRef<STableViewBase> Slate = StaticCastSharedRef<STableViewBase>(View->TakeWidget());
		TickView(*Slate);
		View->SetSelectedItem(ManyItems.Last());
		TickView(*Slate);
		View->ScrollToTop();
		TickView(*Slate);
		TestEqual(FString::Printf(TEXT("%s: scrolled away from the chosen item"), Kind), Slate->GetScrollOffset(), 0.f);
		Slate->OnFocusReceived(FGeometry(), ByNavigation);
		TickView(*Slate);
		TestTrue(FString::Printf(TEXT("%s: focus entering it goes to the chosen item (offset %.2f)"), Kind, Slate->GetScrollOffset()), Slate->GetScrollOffset() > 1.f);
		static_cast<UWidget*>(View)->ReleaseSlateResources(true);
	};
	FocusGoesToChosen(TEXT("List View"), MakeList<UPrismListView>(World));
	FocusGoesToChosen(TEXT("Tile View"), MakeList<UPrismTileView>(World));
	TestTrue(TEXT("With Select Item On Navigation on, entering the tile view selects as CommonUI does"), FocusSelects(SelectingTiles));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismListViewStickFocusTest, "PrismUI.Widgets.ListViewStickFocus", PrismTests::Flags)
bool FPrismListViewStickFocusTest::RunTest(const FString& Parameters)
{
	using namespace PrismListViewTestsPrivate;

	UWorld* World = FindAnyWorld();
	if (!TestNotNull(TEXT("A world to create the entries in"), World))
	{
		return false;
	}
	TGuardValue<bool> AcceptCppEntry(UPrismTestListEntry::StaticClass()->bCooked, true);
	const TArray<UObject*> Items = MakeItems(NumItems);
	const FGeometry Geometry = FGeometry::MakeRoot(ViewSize, FSlateLayoutTransform());
	// Where focus would move to; -1 when it stays. Moving it needs a window, so the manual list checks that part.
	auto TargetOf = [](const TOptional<int32>& Index) { return Index.Get(INDEX_NONE); };

	// The focused item is the view's SelectorItem; in single selection, selecting an item sets it.
	UPrismListView* List = MakeList<UPrismListView>(World);
	if (!TestNotNull(TEXT("The list is created"), List))
	{
		return false;
	}
	List->SetSelectionMode(ESelectionMode::Single);
	List->SetListItems(Items);
	{
		const TSharedRef<SPrismListView<UObject*>> Slate = StaticCastSharedRef<SPrismListView<UObject*>>(List->TakeWidget());
		const TSharedPtr<SPrismScrollFrame> Frame = List->GetScrollFrame();
		TickView(*Slate);
		TestEqual(TEXT("Nothing focused yet: the first row"), TargetOf(Slate->FindItemToFocusInView()), 0);
		List->SetSelectedItem(Items[0]);
		TestEqual(TEXT("A focused row in full view keeps focus"), TargetOf(Slate->FindItemToFocusInView()), INDEX_NONE);

		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f));
		Frame->AdvanceStick(10.f);
		TickView(*Slate);
		const int32 FirstWhole = FMath::CeilToInt32(Slate->GetScrollOffset() - 0.01f);
		TestTrue(TEXT("The stick scrolled the focused row away"), FirstWhole > 0);
		TestEqual(TEXT("Scrolled off the top: focus goes to the first whole row"), TargetOf(Slate->FindItemToFocusInView()), FirstWhole);

		List->SetSelectedItem(Items[NumItems - 1]);
		TestEqual(TEXT("The last row, in full view at the end, keeps focus"), TargetOf(Slate->FindItemToFocusInView()), INDEX_NONE);
		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, 1.f));
		Frame->AdvanceStick(10.f);
		TickView(*Slate);
		const int32 FromEnd = TargetOf(Slate->FindItemToFocusInView());
		TestTrue(TEXT("Scrolled off the bottom: focus goes to a lower row on screen"), FromEnd > 0 && FromEnd < List->GetDisplayedEntryWidgets().Num() - 1);
		TestNotNull(TEXT("...that has a row"), List->GetEntryWidgetFromItem(Items[FMath::Max(FromEnd, 0)]));
		List->SetSelectedItem(Items[FMath::Max(FromEnd, 0)]);
		TestEqual(TEXT("...and keeps it"), TargetOf(Slate->FindItemToFocusInView()), INDEX_NONE);
	}
	static_cast<UWidget*>(List)->ReleaseSlateResources(true);

	// A tile view keeps the column.
	UPrismTileView* Tiles = MakeList<UPrismTileView>(World);
	if (!TestNotNull(TEXT("The tile view is created"), Tiles))
	{
		return false;
	}
	constexpr int32 PerLine = 4;
	// Four 40 wide tiles fit beside the bar in the 200 wide view, five do not.
	Tiles->SetEntryWidth(40.f);
	Tiles->SetEntryHeight(40.f);
	Tiles->SetSelectionMode(ESelectionMode::Single);
	Tiles->SetListItems(Items);
	{
		const TSharedRef<SPrismTileView<UObject*>> Slate = StaticCastSharedRef<SPrismTileView<UObject*>>(Tiles->TakeWidget());
		const TSharedPtr<SPrismScrollFrame> Frame = Tiles->GetScrollFrame();
		TickView(*Slate);
		constexpr int32 Column = 2;
		Tiles->SetSelectedItem(Items[Column]);
		TestEqual(TEXT("Tiles: a tile in full view keeps focus"), TargetOf(Slate->FindItemToFocusInView()), INDEX_NONE);
		Frame->OnAnalogValueChanged(Geometry, Stick(EKeys::Gamepad_RightY, -1.f));
		Frame->AdvanceStick(10.f);
		TickView(*Slate);
		const int32 FirstWholeLine = FMath::CeilToInt32(Slate->GetScrollOffset() / PerLine - 0.01f);
		TestTrue(TEXT("Tiles: the stick scrolled the first line away"), FirstWholeLine > 0);
		TestEqual(TEXT("Tiles: focus goes to the same column of the first whole line"), TargetOf(Slate->FindItemToFocusInView()), FirstWholeLine * PerLine + Column);
	}
	static_cast<UWidget*>(Tiles)->ReleaseSlateResources(true);
	return true;
}

#endif
