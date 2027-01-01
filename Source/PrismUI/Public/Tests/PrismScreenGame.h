#pragma once

// For automation tests only: a game on the screen, for what needs real clicks, keys and focus.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Slate/SceneViewport.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

namespace PrismTests
{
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
				// The engine's loop calls this before Slate's own tick: it ticks the input processors.
				App.FinishedInputThisFrame();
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
}

#endif
