// Items carried between two Prism Tile Views in a running game with a window: with the mouse, the keyboard and a gamepad's keys.

#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Core/PrismSounds.h"
#include "Core/PrismUISettings.h"
#include "Framework/Application/IInputProcessor.h"
#include "Misc/AutomationTest.h"
#include "Slate/SPrismDropMark.h"
#include "Tests/PrismCarouselTestTypes.h"
#include "Tests/PrismScreenGame.h"
#include "Tests/PrismTestCommon.h"
#include "Tests/PrismTileDragTestTypes.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/PrismDragGhost.h"
#include "Widgets/PrismItemDrag.h"
#include "Widgets/PrismTileView.h"
#include "Widgets/PrismTooltip.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismTileDragTestsPrivate
{
	using PrismTests::FScreenGame;

	constexpr float TileSize = 80.f;
	constexpr int32 TilesPerLine = 4;
	constexpr int32 MaxFramesToWait = 200;
	/** More than Slate needs to take a press for a drag. */
	const FVector2D DragStart(14.0, 0.0);

	/** Sees the keys that Prism lets through, as CommonUI does. */
	class FSpy : public IInputProcessor
	{
	public:
		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			Keys.Add(InKeyEvent.GetKey());
			return false;
		}
		TArray<FKey> Keys;
	};

	/** A bag of 12 places and, right of it, a chest of 40 that scrolls. A button lies between them. */
	struct FScreen
	{
		explicit FScreen(FScreenGame& InGame, bool bInAllowDragDrop = true, UClass* InOperationClass = nullptr)
			: Game(InGame)
			, bAllowDragDrop(bInAllowDragDrop)
			, OperationClass(InOperationClass)
			, AcceptCppEntry(UPrismTileDragTestEntry::StaticClass()->bCooked, true)
			, Widget(CreateWidget<UPrismCarouselTestScreen>(InGame.Controller, UPrismCarouselTestScreen::StaticClass()))
			, Behind(NewObject<UPrismTileDragTestGame>())
			, Spy(MakeShared<FSpy>())
		{
			UWidgetTree& Tree = *Widget->WidgetTree;
			UHorizontalBox* Row = Tree.ConstructWidget<UHorizontalBox>();
			Tree.RootWidget = Row;
			Bag = AddView(*Row, TEXT("bag"), 12);
			Between = Tree.ConstructWidget<UPrismButton>();
			Row->AddChildToHorizontalBox(Between)->SetVerticalAlignment(VAlign_Top);
			Chest = AddView(*Row, TEXT("chest"), 40);
			Name(*Bag, 0, TEXT("Sword"));
			Name(*Bag, 1, TEXT("Key"));
			Name(*Bag, 5, TEXT("Apple"));
			Name(*Chest, 1, TEXT("Gem"));
			Widget->AddToViewport();
			Widget->ActivateWidget();
			for (int32 Frame = 0; Frame < MaxFramesToWait && !(GetTile(*Bag, 0) && GetTile(*Chest, 0)); ++Frame)
			{
				Game.Tick();
			}
			Game.Tick(3);
			Game.App.RegisterInputPreProcessor(Spy);
		}

		~FScreen()
		{
			Game.App.UnregisterInputPreProcessor(Spy);
			Widget->RemoveFromParent();
		}

		UPrismTileView* AddView(UHorizontalBox& Row, const TCHAR* ViewName, int32 Places)
		{
			UWidgetTree& Tree = *Widget->WidgetTree;
			USizeBox* Box = Tree.ConstructWidget<USizeBox>();
			Box->SetWidthOverride(TileSize * TilesPerLine + 24.f);
			Box->SetHeightOverride(TileSize * 3.f);
			Row.AddChildToHorizontalBox(Box)->SetVerticalAlignment(VAlign_Top);
			UPrismTileView* View = Tree.ConstructWidget<UPrismTileView>(UPrismTileView::StaticClass(), ViewName);
			FindFProperty<FClassProperty>(UListViewBase::StaticClass(), TEXT("EntryWidgetClass"))->SetObjectPropertyValue_InContainer(View, UPrismTileDragTestEntry::StaticClass());
			FindFProperty<FBoolProperty>(UListViewBase::StaticClass(), TEXT("bAllowDragDrop"))->SetPropertyValue_InContainer(View, bAllowDragDrop);
			FindFProperty<FClassProperty>(UListViewBase::StaticClass(), TEXT("DragDropOperationClass"))->SetObjectPropertyValue_InContainer(View, OperationClass);
			View->SetEntryWidth(TileSize);
			View->SetEntryHeight(TileSize);
			View->SetSelectionMode(ESelectionMode::Single);
			TArray<UObject*> Items;
			for (int32 Index = 0; Index < Places; ++Index)
			{
				Items.Add(NewObject<UPrismTileDragTestItem>(View));
			}
			View->SetListItems(Items);
			Box->SetContent(View);
			Behind->Listen(*View);
			return View;
		}

		static UPrismTileDragTestItem* GetItem(const UPrismTileView& View, int32 Index) { return Cast<UPrismTileDragTestItem>(View.GetItemAt(Index)); }
		static void Name(UPrismTileView& View, int32 Index, const TCHAR* ItemName) { GetItem(View, Index)->Name = ItemName; }
		static FString GetName(const UPrismTileView& View, int32 Index) { return GetItem(View, Index)->Name.ToString(); }

		static SWidget* GetTile(const UPrismTileView& View, int32 Index)
		{
			const UUserWidget* Entry = View.GetEntryWidgetFromItem(View.GetItemAt(Index));
			return Entry ? Entry->GetCachedWidget().Get() : nullptr;
		}

		/** A point of a tile on the screen. Down: 0 is its upper edge, 1 its lower one, more than that is below it. */
		static FVector2D GetCenter(const UPrismTileView& View, int32 Index, float Down = 0.5f)
		{
			const SWidget* Tile = GetTile(View, Index);
			return Tile ? FVector2D(Tile->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, Down))) : FVector2D::ZeroVector;
		}

		FPointerEvent MakeHeld(const FVector2D& Position, const FVector2D& Before) const
		{
			return FPointerEvent(0u, FSlateApplication::CursorPointerIndex, FVector2f(Position), FVector2f(Before), TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::Invalid, 0.f, FModifierKeysState());
		}

		/** Moves the mouse with its left button down. */
		void DragTo(const FVector2D& Position, int32 Frames = 3)
		{
			const FVector2D Before = Game.App.GetCursorPos();
			Game.App.SetCursorPos(Position);
			Game.App.ProcessMouseMoveEvent(MakeHeld(Position, Before));
			Game.Tick(Frames);
		}

		void PressMouse(const FVector2D& Position)
		{
			Game.PointAt(Position);
			Game.App.ProcessMouseButtonDownEvent(nullptr, Game.MakePointer(Position, EKeys::LeftMouseButton, true));
			Game.Tick();
		}

		void ReleaseMouse()
		{
			Game.App.ProcessMouseButtonUpEvent(Game.MakePointer(Game.App.GetCursorPos(), EKeys::LeftMouseButton, false));
			Game.Tick(2);
		}

		void PickUpWithMouse(const UPrismTileView& View, int32 Index)
		{
			const FVector2D Place = GetCenter(View, Index);
			PressMouse(Place);
			DragTo(Place + DragStart);
		}

		void Focus(UPrismTileView& View, int32 Index)
		{
			View.NavigateToIndex(Index);
			Game.Tick(4);
		}

		/** "bag 3", or "elsewhere". */
		FString GetFocus() const
		{
			for (const UPrismTileView* View : { Bag, Chest })
			{
				for (const UUserWidget* Entry : View->GetDisplayedEntryWidgets())
				{
					const TSharedPtr<SWidget> Tile = Entry->GetCachedWidget();
					if (Tile && (Tile->HasUserFocus(0).IsSet() || Tile->HasUserFocusedDescendants(0)))
					{
						return UPrismTileDragTestGame::Describe(View, Cast<UPrismTileDragTestEntry>(Entry)->GetListItem());
					}
				}
			}
			return TEXT("elsewhere");
		}

		/** The carried item's picture on the screen: the name it shows. Empty when there is none. */
		FString GetGhost() const
		{
			for (TObjectIterator<UPrismDragGhost> It; It; ++It)
			{
				if (It->IsInViewport() && It->GetWorld() == Game.World)
				{
					for (TObjectIterator<UPrismDragGhostView> View; View; ++View)
					{
						if (View->GetTypedOuter<UPrismDragGhost>() == *It && View->GetDisplayedEntryWidgets().Num() == 1)
						{
							return Cast<UPrismTileDragTestEntry>(View->GetDisplayedEntryWidgets()[0])->Shown.ToString();
						}
					}
					return TEXT("no entry");
				}
			}
			return FString();
		}

		/** How far the carried picture's middle is from the pointer. */
		double GetGhostDistance() const
		{
			for (TObjectIterator<UPrismDragGhostView> It; It; ++It)
			{
				const UPrismDragGhost* Ghost = It->GetTypedOuter<UPrismDragGhost>();
				if (Ghost && Ghost->IsInViewport() && Ghost->GetWorld() == Game.World)
				{
					return FVector2D::Distance(FVector2D(It->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f))), Game.App.GetCursorPos());
				}
			}
			return UE_BIG_NUMBER;
		}

		FString GetReason() const
		{
			for (TObjectIterator<UPrismTooltipWidget> It; It; ++It)
			{
				if (It->IsInViewport() && It->GetWorld() == Game.World)
				{
					return It->GetContent().Body.ToString();
				}
			}
			return FString();
		}

		FScreenGame& Game;
		bool bAllowDragDrop;
		UClass* OperationClass;
		TGuardValue<bool> AcceptCppEntry;
		TStrongObjectPtr<UPrismCarouselTestScreen> Widget;
		TStrongObjectPtr<UPrismTileDragTestGame> Behind;
		TSharedRef<FSpy> Spy;
		UPrismTileView* Bag = nullptr;
		UPrismTileView* Chest = nullptr;
		UPrismButton* Between = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileDragMouseTest, "PrismUI.Screen.TileDragMouse", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismTileDragMouseTest::RunTest(const FString& Parameters)
{
	using namespace PrismTileDragTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	UPrismTileDragTestGame& Behind = *Screen.Behind;
	PrismSounds::FScopedRecorder Sounds;

	Game.PointAt(Screen.GetCenter(*Screen.Bag, 0));
	Sounds.Take();
	Screen.PickUpWithMouse(*Screen.Bag, 0);
	TestEqual(TEXT("A press and a pull pick the item up"), Behind.Take(), TEXT("up Sword, drag"));
	TestEqual(TEXT("...with a picture of it"), Screen.GetGhost(), TEXT("Sword"));
	TestTrue(TEXT("...under the pointer"), Screen.GetGhostDistance() < 2.0);
	TestTrue(TEXT("...and its tile pale"), Screen.GetTile(*Screen.Bag, 0) && Screen.GetTile(*Screen.Bag, 0)->GetRenderOpacity() < 1.f);
	TestFalse(TEXT("Its own place has no mark"), Screen.Bag->GetDropMark()->IsShown());
	TestNotNull(TEXT("The bag knows what is carried"), Screen.Bag->GetItemDrag());
	TestNull(TEXT("...and the chest has nothing of its own in the air"), Screen.Chest->GetItemDrag());

	Screen.DragTo(Screen.GetCenter(*Screen.Chest, 4));
	TestEqual(TEXT("The game is asked once for the place"), Behind.Take(), TEXT("ask chest 4"));
	TestTrue(TEXT("The place is marked"), Screen.Chest->GetDropMark()->IsShown() && Screen.Chest->GetDropMark()->IsPlaced());
	const FVector2D Marked = FVector2D(Screen.Chest->GetDropMark()->GetMarkWidget()->GetTickSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
	TestTrue(TEXT("...where the tile is"), Marked.Equals(Screen.GetCenter(*Screen.Chest, 4), 2.0));

	// The edge of a tile is "before" or "after" it for the engine. For Prism it is the place.
	Screen.DragTo(Screen.GetCenter(*Screen.Chest, 4, 0.95f));
	TestEqual(TEXT("The tile it comes from does not fade further"), Screen.GetTile(*Screen.Bag, 0)->GetRenderOpacity(), Screen.Bag->GetEffectiveDragLook().SourceOpacity);
	Screen.ReleaseMouse();
	TestEqual(TEXT("Put down, the game hears from where to where"), Behind.Take(), TEXT("ask chest 4, end, drop Sword bag 0 > chest 4"));
	TestEqual(TEXT("...and moved it"), Screen.GetName(*Screen.Chest, 4), TEXT("Sword"));
	TestEqual(TEXT("The picture is gone"), Screen.GetGhost(), FString());
	TestFalse(TEXT("...and the mark"), Screen.Chest->GetDropMark()->IsShown());
	TestEqual(TEXT("...and the tile is itself again"), Screen.GetTile(*Screen.Bag, 0)->GetRenderOpacity(), 1.f);
	TestFalse(TEXT("Slate drags nothing any more"), Game.App.IsDragDropping());
	TestEqual(TEXT("Sounds of the pick up and the drop"), Sounds.Take(), TEXT("Sound.Toggle, Sound.Click"));

	// A refused place.
	Screen.PickUpWithMouse(*Screen.Bag, 1);
	Screen.DragTo(Screen.GetCenter(*Screen.Chest, 2), 6);
	TestTrue(TEXT("The picture of the second item is under the pointer too"), Screen.GetGhostDistance() < 2.0);
	TestEqual(TEXT("A refused place says why"), Screen.GetReason(), TEXT("The key stays in the bag."));
	Screen.DragTo(Screen.GetCenter(*Screen.Bag, 2), 6);
	TestEqual(TEXT("...only while the item is over it"), Screen.GetReason(), FString());
	Screen.DragTo(Screen.GetCenter(*Screen.Chest, 2), 6);
	Behind.Take();
	Sounds.Take();
	Screen.ReleaseMouse();
	TestEqual(TEXT("Put down there, nothing moves"), Behind.Take(), TEXT("ask chest 2, end"));
	TestEqual(TEXT("...with the sound of a refusal"), Sounds.Take(), TEXT("Sound.Error"));
	TestEqual(TEXT("The reason is gone"), Screen.GetReason(), FString());
	TestFalse(TEXT("...and the drag"), Game.App.IsDragDropping());

	// Nothing to pick up, its own place, outside, and Escape.
	Screen.PickUpWithMouse(*Screen.Bag, 3);
	TestEqual(TEXT("An empty place is not picked up"), Behind.Take(), TEXT("up None"));
	TestFalse(TEXT("...so nothing is dragged"), Game.App.IsDragDropping());
	Screen.ReleaseMouse();

	Screen.PickUpWithMouse(*Screen.Bag, 5);
	Screen.ReleaseMouse();
	TestEqual(TEXT("Put back on its own place, nothing is asked"), Behind.Take(), TEXT("up Apple, drag, end"));

	Screen.PickUpWithMouse(*Screen.Bag, 5);
	Screen.DragTo(Screen.GetCenter(*Screen.Bag, 9, 2.5f));
	Screen.ReleaseMouse();
	TestTrue(TEXT("Let go outside, it is over"), Behind.Take().EndsWith(TEXT("end")) && !Screen.Bag->GetItemDrag());

	Screen.PickUpWithMouse(*Screen.Bag, 5);
	Screen.DragTo(Screen.GetCenter(*Screen.Bag, 6));
	Behind.Take();
	Screen.Spy->Keys.Reset();
	Game.Press(EKeys::Escape);
	TestEqual(TEXT("Escape gives up"), Behind.Take(), TEXT("end"));
	TestFalse(TEXT("...also for Slate"), Game.App.IsDragDropping());
	TestFalse(TEXT("...and CommonUI does not see it, which would close the screen"), Screen.Spy->Keys.Contains(EKeys::Escape));
	Screen.ReleaseMouse();
	TestEqual(TEXT("The button let go after that does nothing"), Behind.Take(), FString());

	// A plain click still selects.
	Game.Click(Screen.GetCenter(*Screen.Bag, 5), EKeys::LeftMouseButton);
	TestTrue(TEXT("A click selects as before"), Screen.Bag->GetSelectedItem() == Screen.GetItem(*Screen.Bag, 5));
	TestEqual(TEXT("...and picks nothing up"), Behind.Take(), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileDragEdgeTest, "PrismUI.Screen.TileDragScrollsAtEdges", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismTileDragEdgeTest::RunTest(const FString& Parameters)
{
	using namespace PrismTileDragTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);

	Screen.PickUpWithMouse(*Screen.Bag, 0);
	const FVector2D Middle = Screen.GetCenter(*Screen.Chest, 5);
	Screen.DragTo(Middle, 10);
	TestEqual(TEXT("In the middle the chest stays"), Screen.Chest->GetScrollOffset(), 0.f);
	const FVector2D Edge = Screen.GetCenter(*Screen.Chest, 8, 0.9f);
	Screen.DragTo(Edge);
	const double End = FPlatformTime::Seconds() + 3.0;
	while (FPlatformTime::Seconds() < End && !Screen.GetTile(*Screen.Chest, 36))
	{
		FPlatformProcess::Sleep(0.01f);
		Game.Tick();
	}
	TestNotNull(TEXT("Held at the lower edge it scrolls to the end"), Screen.GetTile(*Screen.Chest, 36));
	Game.Tick(4);
	const UPrismItemDrag* Drag = Screen.Bag->GetItemDrag();
	TestTrue(TEXT("The item is over the place that came under the pointer"), Drag && Screen.Chest->GetIndexForItem(Drag->GetTargetItem()) > 20);
	Screen.Behind->Take();
	Screen.ReleaseMouse();
	TestTrue(TEXT("...and goes there"), Screen.Behind->Take().Contains(TEXT("drop Sword bag 0 > chest")));

	// The tile it comes from scrolls away: its widget becomes another item's, which is not pale.
	const int32 Last = 39;
	Screen.Name(*Screen.Chest, Last, TEXT("Ring"));
	Screen.Chest->ScrollToBottom();
	Game.Tick(20);
	Screen.PickUpWithMouse(*Screen.Chest, Last);
	Screen.Chest->ScrollToTop();
	Game.Tick(30);
	bool bAnyPale = false;
	for (const UUserWidget* Entry : Screen.Chest->GetDisplayedEntryWidgets())
	{
		bAnyPale |= Entry->GetCachedWidget()->GetRenderOpacity() < 1.f;
	}
	TestFalse(TEXT("No other tile is pale"), bAnyPale);
	TestNotNull(TEXT("...and the item is still in the air"), Screen.Chest->GetItemDrag());
	Game.Press(EKeys::Escape);
	Screen.ReleaseMouse();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileDragKeysTest, "PrismUI.Screen.TileDragKeys", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismTileDragKeysTest::RunTest(const FString& Parameters)
{
	using namespace PrismTileDragTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	UPrismTileDragTestGame& Behind = *Screen.Behind;
	PrismSounds::FScopedRecorder Sounds;
	// Without a Move Action in the settings: M and the gamepad's left face button, whatever the project chose.
	UPrismUISettings* Settings = GetMutableDefault<UPrismUISettings>();
	TGuardValue<TSoftObjectPtr<UInputAction>> NoAction(Settings->MoveAction, nullptr);

	Screen.Focus(*Screen.Bag, 0);
	TestEqual(TEXT("The focus starts on the sword"), Screen.GetFocus(), TEXT("bag 0"));
	Game.Press(EKeys::M);
	TestEqual(TEXT("M picks it up"), Behind.Take(), TEXT("up Sword, drag"));
	TestEqual(TEXT("...with its picture"), Screen.GetGhost(), TEXT("Sword"));
	Game.Press(EKeys::Right);
	TestEqual(TEXT("Right carries it on, and the focus with it"), Screen.GetFocus() + TEXT(", ") + Behind.Take(), TEXT("bag 1, ask bag 1"));
	Game.Press(EKeys::Right);
	Game.Press(EKeys::Right);
	Behind.Take();
	Game.Press(EKeys::Right);
	TestEqual(TEXT("At the line's end it goes to the chest, past the button between"), Screen.GetFocus() + TEXT(", ") + Behind.Take(), TEXT("chest 0, ask chest 0"));
	TestTrue(TEXT("...which marks the place"), Screen.Chest->GetDropMark()->IsPlaced() && !Screen.Bag->GetDropMark()->IsShown());
	Game.Press(EKeys::Down);
	Game.Press(EKeys::Down);
	Game.Press(EKeys::Down);
	Game.Tick(6);
	TestEqual(TEXT("Down goes on to places that were not in view"), Screen.GetFocus(), TEXT("chest 12"));
	TestTrue(TEXT("...and the mark comes along"), Screen.Chest->GetDropMark()->IsPlaced());
	Behind.Take();
	Sounds.Take();
	Screen.Spy->Keys.Reset();
	Game.Press(EKeys::Enter);
	TestEqual(TEXT("Accept puts it down"), Behind.Take(), TEXT("ask chest 12, end, drop Sword bag 0 > chest 12"));
	TestEqual(TEXT("...with its sound"), Sounds.Take(), TEXT("Sound.Click"));
	TestEqual(TEXT("...and the focus stays there"), Screen.GetFocus(), TEXT("chest 12"));
	TestFalse(TEXT("Nobody else sees that key"), Screen.Spy->Keys.Contains(EKeys::Enter));
	TestNull(TEXT("...so the tile is not clicked too"), Screen.Chest->GetSelectedItem<UObject>());

	Screen.Chest->ScrollToTop();
	Game.Tick(20);

	// A refused place keeps the item in the air, and Back takes it home. The gamepad's keys do the same.
	Screen.Focus(*Screen.Bag, 1);
	Game.Press(EKeys::Gamepad_FaceButton_Left);
	TestEqual(TEXT("The gamepad's left face button picks up"), Behind.Take(), TEXT("up Key, drag"));
	Game.Press(EKeys::Gamepad_DPad_Right);
	Game.Press(EKeys::Gamepad_DPad_Right);
	Game.Press(EKeys::Gamepad_DPad_Right);
	Game.Tick(4);
	TestEqual(TEXT("A refused place says why"), Screen.GetFocus() + TEXT(", ") + Screen.GetReason(), TEXT("chest 0, The key stays in the bag."));
	Sounds.Take();
	Behind.Take();
	Game.Press(EKeys::Gamepad_FaceButton_Bottom);
	TestEqual(TEXT("Accept there does not put it down"), Behind.Take(), TEXT("ask chest 0"));
	TestNotNull(TEXT("...it is still carried"), Screen.Bag->GetItemDrag());
	TestEqual(TEXT("...and the refusal is heard"), Sounds.Take(), TEXT("Sound.Error"));
	Game.Press(EKeys::X);
	TestFalse(TEXT("Other keys do nothing meanwhile"), Screen.Spy->Keys.Contains(EKeys::X));
	Game.Press(EKeys::Gamepad_FaceButton_Right);
	Game.Tick(4);
	TestEqual(TEXT("Back gives up, and the focus goes home"), Screen.GetFocus() + TEXT(", ") + Behind.Take(), TEXT("bag 1, end"));
	TestFalse(TEXT("...without closing the screen"), Screen.Spy->Keys.Contains(EKeys::Gamepad_FaceButton_Right));
	TestEqual(TEXT("The reason is gone"), Screen.GetReason(), FString());

	// Nothing to pick up.
	Screen.Focus(*Screen.Bag, 3);
	Game.Press(EKeys::M);
	TestEqual(TEXT("An empty place is not picked up"), Behind.Take(), TEXT("up None"));
	TestNull(TEXT("...so nothing is carried"), Screen.Bag->GetItemDrag());

	// The stick.
	Screen.Focus(*Screen.Bag, 5);
	Game.Press(EKeys::M);
	Behind.Take();
	Game.App.ProcessAnalogInputEvent(FAnalogInputEvent(EKeys::Gamepad_LeftX, FModifierKeysState(), 0u, false, 0, 0, 1.f));
	Game.App.ProcessAnalogInputEvent(FAnalogInputEvent(EKeys::Gamepad_LeftX, FModifierKeysState(), 0u, false, 0, 0, 0.f));
	Game.Tick(3);
	TestEqual(TEXT("The stick carries it too"), Screen.GetFocus() + TEXT(", ") + Behind.Take(), TEXT("bag 6, ask bag 6"));

	// The edges: nothing above the first line, and below the last one.
	Game.Press(EKeys::Up);
	Game.Press(EKeys::Up);
	TestEqual(TEXT("Up stops at the first line"), Screen.GetFocus(), TEXT("bag 2"));
	Game.Press(EKeys::Left);
	Game.Press(EKeys::Left);
	Game.Press(EKeys::Left);
	TestEqual(TEXT("Left stops at the line's start"), Screen.GetFocus(), TEXT("bag 0"));

	// The player takes the mouse: a click on a place puts it down there.
	Game.Click(Screen.GetCenter(*Screen.Bag, 10), EKeys::LeftMouseButton);
	TestTrue(TEXT("A click puts it down where it is"), Behind.Take().EndsWith(TEXT("end, drop Apple bag 5 > bag 10")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileDragEndsTest, "PrismUI.Screen.TileDragEnds", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismTileDragEndsTest::RunTest(const FString& Parameters)
{
	using namespace PrismTileDragTestsPrivate;
	FScreenGame Game;
	FScreen Screen(Game);
	UPrismTileDragTestGame& Behind = *Screen.Behind;

	TestFalse(TEXT("Pick Up Item refuses what the game refuses"), Screen.Bag->PickUpItem(Screen.GetItem(*Screen.Bag, 3)));
	TestFalse(TEXT("...and an item of another view"), Screen.Bag->PickUpItem(Screen.GetItem(*Screen.Chest, 1)));
	Behind.Take();

	// From a menu's Move row: the focus is not in the bag yet.
	TestTrue(TEXT("Pick Up Item carries with the keys"), Screen.Bag->PickUpItem(Screen.GetItem(*Screen.Bag, 0)));
	Game.Tick(5);
	TestEqual(TEXT("...and brings the focus"), Screen.GetFocus(), TEXT("bag 0"));
	TestNotNull(TEXT("...and is not taken for a lost focus"), Screen.Bag->GetItemDrag());
	Screen.Between->SetFocus();
	Game.Tick(3);
	TestNull(TEXT("The focus moved elsewhere by the game ends it"), Screen.Bag->GetItemDrag());
	TestTrue(TEXT("...and stays there"), Screen.Between->HasAnyUserFocus() || Screen.Between->HasFocusedDescendants());

	Behind.Take();
	Screen.Bag->PickUpItem(Screen.GetItem(*Screen.Bag, 0));
	Screen.Chest->PickUpItem(Screen.GetItem(*Screen.Chest, 1));
	TestEqual(TEXT("One item is carried at a time"), Behind.Take(), TEXT("up Sword, drag, end, up Gem, drag"));
	Screen.Chest->CancelItemDrag();
	TestNull(TEXT("Cancel Item Drag ends it"), Screen.Chest->GetItemDrag());

	Screen.PickUpWithMouse(*Screen.Bag, 0);
	Screen.Bag->RemoveItem(Screen.GetItem(*Screen.Bag, 0));
	Game.Tick(3);
	TestTrue(TEXT("An item the game takes away is not carried on"), !Screen.Bag->GetItemDrag() && !Game.App.IsDragDropping());
	Screen.ReleaseMouse();

	Screen.PickUpWithMouse(*Screen.Bag, 0);
	TestNotNull(TEXT("The key is in the air"), Screen.Bag->GetItemDrag());
	Screen.Bag->SetIsEnabled(false);
	Game.Tick(3);
	TestTrue(TEXT("A disabled view ends it"), !Screen.Bag->GetItemDrag() && !Game.App.IsDragDropping());
	Screen.Bag->SetIsEnabled(true);
	Screen.ReleaseMouse();

	Screen.PickUpWithMouse(*Screen.Bag, 0);
	TestNotNull(TEXT("The key is in the air again"), Screen.Bag->GetItemDrag());
	Game.App.OnApplicationActivationStateChanged().Broadcast(false);
	TestTrue(TEXT("Another window in front ends it"), !Screen.Bag->GetItemDrag() && !Game.App.IsDragDropping());
	Game.App.OnApplicationActivationStateChanged().Broadcast(true);
	Screen.ReleaseMouse();

	Screen.PickUpWithMouse(*Screen.Bag, 0);
	TestNotNull(TEXT("And once more"), Screen.Bag->GetItemDrag());
	Screen.Widget->RemoveFromParent();
	Game.Tick(3);
	TestTrue(TEXT("The screen closing ends it"), !Screen.Bag->GetItemDrag() && !Game.App.IsDragDropping());
	TestEqual(TEXT("...and takes the picture along"), Screen.GetGhost(), FString());
	Screen.ReleaseMouse();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismTileDragOffTest, "PrismUI.Screen.TileDragOff", PrismTests::Flags | EAutomationTestFlags::NonNullRHI)
bool FPrismTileDragOffTest::RunTest(const FString& Parameters)
{
	using namespace PrismTileDragTestsPrivate;
	FScreenGame Game;
	{
		FScreen Screen(Game, /*bAllowDragDrop*/ false);
		TestNull(TEXT("Without Allow Drag Drop a view has no mark to draw"), Screen.Bag->GetDropMark().Get());
		Screen.PickUpWithMouse(*Screen.Bag, 0);
		TestFalse(TEXT("The mouse drags nothing"), Game.App.IsDragDropping());
		Screen.ReleaseMouse();
		Screen.Focus(*Screen.Bag, 0);
		Screen.Spy->Keys.Reset();
		Game.Press(EKeys::M);
		TestFalse(TEXT("Nor does Pick Up Item"), Screen.Bag->PickUpItem(Screen.GetItem(*Screen.Bag, 0)));
		TestEqual(TEXT("The game is not asked"), Screen.Behind->Take(), FString());
	}
	{
		// A game that has its own way with the engine's operation keeps it.
		FScreen Screen(Game, /*bAllowDragDrop*/ true, UDragDropOperation::StaticClass());
		TestNull(TEXT("With the game's own operation Prism draws no mark either"), Screen.Bag->GetDropMark().Get());
		Screen.PickUpWithMouse(*Screen.Bag, 0);
		TestTrue(TEXT("The engine drags"), Game.App.IsDragDropping());
		TestNull(TEXT("...and Prism carries nothing"), Screen.Bag->GetItemDrag());
		TestEqual(TEXT("...and asks nothing"), Screen.Behind->Take(), FString());
		Game.App.CancelDragDrop();
		Screen.ReleaseMouse();
	}
	return true;
}

#endif
