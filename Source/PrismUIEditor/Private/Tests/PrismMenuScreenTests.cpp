// A Prism Menu in a running game with a window: opened, used and closed with the mouse, the keyboard and a gamepad's key.

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Core/PrismUISettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "Extensions/UIComponentUserWidgetExtension.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/FeedbackContext.h"
#include "Slate/SceneViewport.h"
#include "Tests/PrismMenuScreenTestListener.h"
#include "UIComponentUtils.h"
#include "UIComponentWidgetBlueprintExtension.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismMenu.h"
#include "Widgets/PrismMenuRow.h"
#include "Widgets/PrismShape.h"
#include "Widgets/PrismShowMenu.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismMenuScreenTestsPrivate
{
	constexpr int32 MaxFramesToWait = 30;
	/** The keyboard's Menu key, which has no FKey. */
	constexpr uint32 MenuKeyCode = 0x5D;

	/** A running game with one player in a window of its own. */
	struct FScreenGame
	{
		FScreenGame()
			: App(FSlateApplication::Get())
			, CursorBefore(App.GetCursorPos())
			, GameInstance(NewObject<UGameInstance>(GEngine))
		{
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			UGameViewportClient* Client = NewObject<UGameViewportClient>(GEngine);
			GameInstance->GetWorldContext()->GameViewport = Client;
			Client->Init(*GameInstance->GetWorldContext(), GameInstance.Get(), /*bCreateNewAudioDevice*/ false);

			ViewportWidget = SNew(SViewport).EnableGammaCorrection(false);
			Window = SNew(SWindow).AutoCenter(EAutoCenter::None).ScreenPosition(FVector2D(60.0, 60.0)).ClientSize(FVector2D(1280.0, 720.0)).FocusWhenFirstShown(false)
			[
				ViewportWidget.ToSharedRef()
			];
			App.AddWindow(Window.ToSharedRef());
			SceneViewport = Client->CreateViewport(ViewportWidget);
			ViewportWidget->SetViewportInterface(SceneViewport.ToSharedRef());

			Player = NewObject<ULocalPlayer>(GEngine);
			GameInstance->AddLocalPlayer(Player, FPlatformUserId::CreateFromInternalId(0));
			Controller = World->SpawnActor<APlayerController>();
			World->AddController(Controller);
			Controller->SetPlayer(Player);
			Tick(3);
		}

		~FScreenGame()
		{
			App.ClearUserFocus(0);
			GameInstance->GetWorldContext()->GameViewport->RemoveAllViewportWidgets();
			App.RequestDestroyWindow(Window.ToSharedRef());
			App.SetCursorPos(CursorBefore);
			App.Tick();
			GameInstance->Shutdown();
			ViewportWidget.Reset();
			SceneViewport.Reset();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		void Tick(int32 Frames = 1)
		{
			for (int32 Frame = 0; Frame < Frames; ++Frame)
			{
				App.Tick();
			}
		}

		void Press(const FKey& PressedKey, bool bShift = false, uint32 KeyCode = 0)
		{
			const FModifierKeysState Modifiers(bShift, false, false, false, false, false, false, false, false);
			App.ProcessKeyDownEvent(FKeyEvent(PressedKey, Modifiers, 0, false, 0, KeyCode));
			App.ProcessKeyUpEvent(FKeyEvent(PressedKey, Modifiers, 0, false, 0, KeyCode));
			Tick(2);
		}

		void PointAt(const FVector2D& Position)
		{
			App.SetCursorPos(Position);
			App.ProcessMouseMoveEvent(MakePointer(Position, EKeys::Invalid, false));
			Tick(2);
		}

		void Click(const FVector2D& Position, const FKey& Button)
		{
			PointAt(Position);
			App.ProcessMouseButtonDownEvent(nullptr, MakePointer(Position, Button, true));
			Tick();
			App.ProcessMouseButtonUpEvent(MakePointer(Position, Button, false));
			Tick(2);
		}

		FPointerEvent MakePointer(const FVector2D& Position, const FKey& Button, bool bDown) const
		{
			return FPointerEvent(0u, FSlateApplication::CursorPointerIndex, FVector2f(Position), FVector2f(Position), bDown ? TSet<FKey>({ Button }) : TSet<FKey>(), Button, 0.f, FModifierKeysState());
		}

		TSharedPtr<SWidget> GetFocused() const { return App.GetUserFocusedWidget(0); }

		FSlateApplication& App;
		FVector2D CursorBefore;
		TStrongObjectPtr<UGameInstance> GameInstance;
		TSharedPtr<SWindow> Window;
		TSharedPtr<SViewport> ViewportWidget;
		TSharedPtr<FSceneViewport> SceneViewport;
		UWorld* World = nullptr;
		ULocalPlayer* Player = nullptr;
		APlayerController* Controller = nullptr;
	};

	FVector2D GetCenter(const UWidget* Widget)
	{
		return Widget ? FVector2D(Widget->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f))) : FVector2D::ZeroVector;
	}

	FBox2D GetBox(const FGeometry& Geometry)
	{
		const FVector2D Position(Geometry.GetAbsolutePosition());
		return FBox2D(Position, Position + FVector2D(Geometry.GetAbsoluteSize()));
	}

	/** A Widget Blueprint with the component on a whole area and on a button inside it, and a button without one. */
	UWidgetBlueprint* MakeBag()
	{
		UPackage* Package = CreatePackage(TEXT("/Temp/PrismMenuComponent/WBP_Bag"));
		UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
		Factory->ParentClass = UUserWidget::StaticClass();
		UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, TEXT("WBP_Bag"), RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
		if (!Blueprint)
		{
			return nullptr;
		}
		UBorder* Area = Blueprint->WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Area"));
		UVerticalBox* Rows = Blueprint->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Rows"));
		Blueprint->WidgetTree->RootWidget = Area;
		Area->SetPadding(FMargin(200.f, 120.f));
		Area->SetContent(Rows);
		Rows->AddChildToVerticalBox(Blueprint->WidgetTree->ConstructWidget<UPrismButton>(UPrismButton::StaticClass(), TEXT("Btn_Sword")));
		Rows->AddChildToVerticalBox(Blueprint->WidgetTree->ConstructWidget<UPrismButton>(UPrismButton::StaticClass(), TEXT("Btn_Close")));
		for (const TCHAR* Name : { TEXT("Area"), TEXT("Btn_Sword") })
		{
			FText Error;
			if (!FUIComponentUtils::AddComponent(nullptr, Blueprint, UPrismMenuComponent::StaticClass(), Name, Error))
			{
				return nullptr;
			}
		}
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		return Blueprint->Status == BS_UpToDate ? Blueprint : nullptr;
	}

	/** The bag on the screen of a running game. */
	struct FBag
	{
		FBag(const FScreenGame& Game, UWidgetBlueprint* Blueprint)
			: Screen(CreateWidget<UUserWidget>(Game.Controller, TSubclassOf<UUserWidget>(Blueprint->GeneratedClass)))
			, Listener(NewObject<UPrismMenuScreenTestListener>(GetTransientPackage()))
		{
			Screen->AddToViewport();
			Sword = Screen->GetWidgetFromName(TEXT("Btn_Sword"));
			CloseButton = Screen->GetWidgetFromName(TEXT("Btn_Close"));
			SwordMenu = FindMenu(TEXT("Btn_Sword"));
			AreaMenu = FindMenu(TEXT("Area"));
		}

		~FBag() { Screen->RemoveFromParent(); }

		UPrismMenuComponent* FindMenu(FName Owner) const
		{
			const UUIComponentUserWidgetExtension* Extension = Screen->GetExtension<UUIComponentUserWidgetExtension>();
			UPrismMenuComponent* Menu = Extension ? Cast<UPrismMenuComponent>(Extension->GetComponent(UPrismMenuComponent::StaticClass(), Owner)) : nullptr;
			if (Menu)
			{
				Menu->OnMenuOpening.AddDynamic(Listener.Get(), &UPrismMenuScreenTestListener::HandleOpening);
				Menu->OnItemChosen.AddDynamic(Listener.Get(), &UPrismMenuScreenTestListener::HandleChosen);
				Menu->OnMenuClosed.AddDynamic(Listener.Get(), &UPrismMenuScreenTestListener::HandleClosed);
			}
			return Menu;
		}

		TStrongObjectPtr<UUserWidget> Screen;
		TStrongObjectPtr<UPrismMenuScreenTestListener> Listener;
		UWidget* Sword = nullptr;
		UWidget* CloseButton = nullptr;
		UPrismMenuComponent* SwordMenu = nullptr;
		UPrismMenuComponent* AreaMenu = nullptr;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismMenuScreenTest, "PrismUI.Editor.MenuOnScreen",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismMenuScreenTest::RunTest(const FString& Parameters)
{
	using namespace PrismMenuScreenTestsPrivate;
	UWidgetBlueprint* Blueprint = MakeBag();
	if (!TestNotNull(TEXT("A Widget Blueprint with the component on two widgets compiles"), Blueprint))
	{
		return false;
	}
	FScreenGame Game;
	FBag Bag(Game, Blueprint);
	if (!TestTrue(TEXT("The screen has its components"), Bag.Sword && Bag.CloseButton && Bag.SwordMenu && Bag.AreaMenu))
	{
		return false;
	}
	for (int32 Frame = 0; Frame < MaxFramesToWait && Bag.Sword->GetCachedGeometry().GetLocalSize().IsNearlyZero(); ++Frame)
	{
		Game.Tick();
	}
	UPrismMenuScreenTestListener& Listener = *Bag.Listener;
	const auto IsInMenu = [&Game](const UPrismMenuComponent* Component)
	{
		return Component->IsMenuOpen() && Game.GetFocused() == Component->GetMenu()->GetCachedWidget();
	};

	// Only the mouse.
	const FVector2D OnSword = GetCenter(Bag.Sword);
	Game.Click(OnSword, EKeys::RightMouseButton);
	if (!TestTrue(TEXT("A right click opens the menu of the inner widget, with the focus"), IsInMenu(Bag.SwordMenu) && !Bag.AreaMenu->IsMenuOpen()))
	{
		return false;
	}
	TestTrue(TEXT("...at the pointer"), GetBox(Bag.SwordMenu->GetMenu()->GetPanel()->GetCachedGeometry()).ExpandBy(1.0).IsInside(OnSword));
	TestEqual(TEXT("...with nothing highlighted"), Bag.SwordMenu->GetMenu()->GetHighlightedIndex(), INDEX_NONE);
	Game.Click(GetCenter(Bag.SwordMenu->GetMenu()->GetRow(1)), EKeys::LeftMouseButton);
	const UPrismMenu* Submenu = Bag.SwordMenu->IsMenuOpen() ? Bag.SwordMenu->GetMenu()->GetSubmenu() : nullptr;
	if (!TestTrue(TEXT("A click on a row with a submenu opens it, and the focus stays"), Submenu && IsInMenu(Bag.SwordMenu)))
	{
		return false;
	}
	Game.Click(GetCenter(Submenu->GetRow(0)), EKeys::LeftMouseButton);
	TestEqual(TEXT("A click on its row chooses it"), Listener.Take(), FString(TEXT("SendChest, closed")));
	TestTrue(TEXT("The focus is back on the widget"), !Bag.SwordMenu->IsMenuOpen() && Bag.Sword->HasFocusedDescendants());

	Game.Click(OnSword, EKeys::RightMouseButton);
	// Left of the menu, which opened over the other button's middle.
	const FVector2D OnCloseButton(Bag.CloseButton->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.1f, 0.5f)));
	Game.Click(OnCloseButton, EKeys::LeftMouseButton);
	TestEqual(TEXT("A click outside closes it"), Listener.Take(), FString(TEXT("closed")));
	TestTrue(TEXT("...and the focus goes to what was clicked"), Bag.CloseButton->HasFocusedDescendants());
	Game.Click(OnCloseButton, EKeys::RightMouseButton);
	TestTrue(TEXT("A widget without one opens that of the area around it"), Bag.AreaMenu->IsMenuOpen() && !Bag.SwordMenu->IsMenuOpen());
	Game.Click(OnSword, EKeys::RightMouseButton);
	TestTrue(TEXT("A right click elsewhere closes it and opens the other"), !Bag.AreaMenu->IsMenuOpen() && IsInMenu(Bag.SwordMenu));
	Bag.SwordMenu->CloseMenu();
	Listener.Take();

	// Only the keyboard, with the pointer at rest where the menu opens.
	Bag.Sword->SetKeyboardFocus();
	const TSharedPtr<SWidget> SwordFocus = Game.GetFocused();
	TestTrue(TEXT("The sword has the focus"), SwordFocus && Bag.Sword->HasFocusedDescendants());
	Game.PointAt(FVector2D(Bag.Sword->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.65f, 1.8f))));
	for (const bool bMenuKey : { false, true })
	{
		Game.Press(bMenuKey ? FKey() : EKeys::F10, /*bShift*/ !bMenuKey, bMenuKey ? MenuKeyCode : 0);
		if (!TestTrue(bMenuKey ? TEXT("The Menu key opens it") : TEXT("Shift+F10 opens it"), IsInMenu(Bag.SwordMenu)))
		{
			return false;
		}
		TestEqual(TEXT("...on the first row, whatever the pointer rests on"), Bag.SwordMenu->GetMenu()->GetHighlightedIndex(), 0);
		Game.Press(EKeys::Down);
		Game.Press(EKeys::Right);
		TestTrue(TEXT("The focus stays on the first menu in a submenu"), IsInMenu(Bag.SwordMenu) && Bag.SwordMenu->GetMenu()->GetSubmenu());
		Game.Press(EKeys::Enter);
		TestEqual(TEXT("A row of the submenu is chosen"), Listener.Take(), FString(TEXT("SendChest, closed")));
		TestTrue(TEXT("The focus is back where it was"), Game.GetFocused() == SwordFocus);
	}
	Game.Press(EKeys::F10);
	TestFalse(TEXT("F10 alone is not its key"), Bag.SwordMenu->IsMenuOpen());

	// The Menu Action, as a gamepad has it.
	TStrongObjectPtr<UInputAction> Action(NewObject<UInputAction>(GetTransientPackage()));
	TStrongObjectPtr<UInputMappingContext> Mapping(NewObject<UInputMappingContext>(GetTransientPackage()));
	Mapping->MapKey(Action.Get(), EKeys::Gamepad_FaceButton_Top);
	FModifyContextOptions Now;
	Now.bForceImmediately = true;
	Game.Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Mapping.Get(), 0, Now);
	{
		const TGuardValue<TSoftObjectPtr<UInputAction>> MenuAction(GetMutableDefault<UPrismUISettings>()->MenuAction, TSoftObjectPtr<UInputAction>(Action.Get()));
		Game.Press(EKeys::Gamepad_FaceButton_Top);
		TestTrue(TEXT("The Menu Action's key opens it"), IsInMenu(Bag.SwordMenu));
		Game.Press(EKeys::Gamepad_DPad_Down);
		Game.Press(EKeys::Gamepad_DPad_Right);
		// CommonUI keeps a gamepad's pointer on the middle of what has the focus, and turns its accept button into a click there.
		// It moves the pointer with the engine's own ticker, which does not run inside a test.
		Game.App.SetCursorPos(GetCenter(Bag.SwordMenu->GetMenu()));
		Game.Press(EKeys::Gamepad_FaceButton_Bottom);
		TestEqual(TEXT("...and the gamepad chooses in it"), Listener.Take(), FString(TEXT("SendChest, closed")));
		TestTrue(TEXT("The focus is back where it was"), Game.GetFocused() == SwordFocus);
	}

	Listener.bNothingToOffer = true;
	Game.Press(EKeys::F10, /*bShift*/ true);
	TestFalse(TEXT("With no rows there is no menu"), Bag.SwordMenu->IsMenuOpen());
	Listener.bNothingToOffer = false;

	// At the corners of the screen it turns and stays inside.
	const FBox2D Screen = GetBox(Game.ViewportWidget->GetCachedGeometry());
	for (const FVector2D& Corner : { FVector2D(0.0, 0.0), FVector2D(1.0, 0.0), FVector2D(0.0, 1.0), FVector2D(1.0, 1.0) })
	{
		const FVector2D Point = Screen.Min + FVector2D(4.0, 4.0) + (Screen.GetSize() - FVector2D(8.0, 8.0)) * Corner;
		Game.Click(Point, EKeys::RightMouseButton);
		if (TestTrue(FString::Printf(TEXT("Corner %s: the menu opens"), *Corner.ToString()), Bag.AreaMenu->IsMenuOpen()))
		{
			Game.Press(EKeys::Up);
			Game.Press(EKeys::Right);
			const UPrismMenu* Menu = Bag.AreaMenu->GetMenu();
			const FBox2D MenuBox = GetBox(Menu->GetPanel()->GetCachedGeometry());
			TestTrue(FString::Printf(TEXT("...%s inside %s"), *MenuBox.ToString(), *Screen.ToString()), MenuBox.GetArea() > 100.0 && Screen.ExpandBy(1.0).IsInside(MenuBox));
			if (TestNotNull(TEXT("...with its submenu"), Menu->GetSubmenu()))
			{
				const FBox2D SubmenuBox = GetBox(Menu->GetSubmenu()->GetPanel()->GetCachedGeometry());
				TestTrue(FString::Printf(TEXT("...%s inside too"), *SubmenuBox.ToString()), SubmenuBox.GetArea() > 100.0 && Screen.ExpandBy(1.0).IsInside(SubmenuBox));
				TestTrue(TEXT("...beside it, not over it"), SubmenuBox.Overlap(MenuBox).GetSize().X < 0.1 * MenuBox.GetSize().X);
			}
			Bag.AreaMenu->CloseMenu();
		}
	}
	Listener.Take();

	// The node.
	for (const bool bChoose : { true, false })
	{
		Bag.Sword->SetKeyboardFocus();
		UPrismShowMenuAction* Node = UPrismShowMenuAction::ShowPrismMenu(Bag.Sword, { UPrismMenuItem::MakePrismMenuItem(TEXT("Trade"), INVTEXT("Trade"), NAME_None) }, Bag.Sword, nullptr, NAME_None, nullptr);
		Node->OnChosen.AddDynamic(&Listener, &UPrismMenuScreenTestListener::HandleChosen);
		Node->OnCancelled.AddDynamic(&Listener, &UPrismMenuScreenTestListener::HandleCancelled);
		Node->Activate();
		TestTrue(TEXT("The node opens a menu"), Node->GetMenu() && Node->GetMenu()->IsOpen());
		Game.Press(bChoose ? EKeys::Enter : EKeys::Escape);
		TestEqual(TEXT("...and goes on once"), Listener.Take(), FString(bChoose ? TEXT("Trade") : TEXT("cancelled")));
	}

	// The widget is taken away with its menu open.
	Game.Press(EKeys::F10, /*bShift*/ true);
	TestTrue(TEXT("Open once more"), Bag.SwordMenu->IsMenuOpen());
	Bag.Screen->RemoveFromParent();
	Game.Tick();
	TestFalse(TEXT("The widget goes: so does its menu"), Bag.SwordMenu->IsMenuOpen());
	return true;
}

#endif
