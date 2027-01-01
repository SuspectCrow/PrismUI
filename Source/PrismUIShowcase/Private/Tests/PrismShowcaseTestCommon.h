#pragma once

// What the tests of the showcase share: a game with the showcase open in it.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Blueprint/WidgetTree.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Input/HittestGrid.h"
#include "PrismShowcase.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SVirtualWindow.h"

namespace PrismShowcaseTests
{
	inline constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	inline const TCHAR* const ShowcasePath = TEXT("/PrismUI/Showcase/WBP_PrismShowcase.WBP_PrismShowcase_C");

	/** A running game with one player and no window, and the showcase open in it. */
	struct FGame
	{
		FGame()
		{
			GameInstance.Reset(NewObject<UGameInstance>(GEngine));
			GameInstance->InitializeStandalone();
			World = GameInstance->GetWorld();
			UGameViewportClient* Viewport = NewObject<UGameViewportClient>(GEngine);
			GameInstance->GetWorldContext()->GameViewport = Viewport;
			Viewport->Init(*GameInstance->GetWorldContext(), GameInstance.Get(), /*bCreateNewAudioDevice*/ false);
			ULocalPlayer* Player = NewObject<ULocalPlayer>(GEngine);
			GameInstance->AddLocalPlayer(Player, FPlatformUserId::CreateFromInternalId(0));
			APlayerController* Controller = World->SpawnActor<APlayerController>();
			World->AddController(Controller);
			Controller->SetPlayer(Player);
			if (UClass* Class = LoadClass<UPrismShowcase>(nullptr, ShowcasePath))
			{
				Showcase.Reset(CreateWidget<UPrismShowcase>(Controller, Class));
			}
		}

		~FGame()
		{
			Showcase.Reset();
			GameInstance->Shutdown();
			GEngine->DestroyWorldContext(World);
			World->DestroyWorld(false);
		}

		template <typename WidgetType>
		WidgetType* Find(const TCHAR* Name) const { return Showcase->WidgetTree->FindWidget<WidgetType>(Name); }

		/** Opens the page of that class. */
		template <typename PageType>
		PageType* Open() const
		{
			const int32 Index = Showcase->Pages.IndexOfByPredicate([](const FPrismShowcasePageEntry& Page)
			{
				const UClass* Class = Page.Widget.LoadSynchronous();
				return Class && Class->IsChildOf<PageType>();
			});
			Showcase->ShowPage(Index);
			return Cast<PageType>(Showcase->GetPage());
		}

		TStrongObjectPtr<UGameInstance> GameInstance;
		TStrongObjectPtr<UPrismShowcase> Showcase;
		UWorld* World = nullptr;
	};
}

#endif
