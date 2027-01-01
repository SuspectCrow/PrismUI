#include "PrismShowcaseOpener.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PrismShowcase.h"
#include "PrismUIShowcaseModule.h"
#include "TimerManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismShowcaseOpener)

void APrismShowcaseOpener::BeginPlay()
{
	Super::BeginPlay();
	// Not at once: the player and the game's viewport are ready, and focus reaches the screen, a frame later.
	GetWorldTimerManager().SetTimerForNextTick(this, &APrismShowcaseOpener::Open);
}

void APrismShowcaseOpener::Open()
{
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const ULocalPlayer* LocalPlayer = Player ? Player->GetLocalPlayer() : nullptr;
	if (!ShowcaseClass || !LocalPlayer)
	{
		UE_LOG(LogPrismUIShowcase, Warning, TEXT("[Opener] Class=%s Player=%s Result=NotOpened"), *GetNameSafe(ShowcaseClass), *GetNameSafe(Player));
		return;
	}
	if (LocalPlayer->ViewportClient)
	{
		// Play In Editor leaves focus in the editor until the first click, and keys would do nothing until then.
		FSlateApplication::Get().SetUserFocus(LocalPlayer->GetControllerId(), LocalPlayer->ViewportClient->GetGameViewportWidget());
	}
	UPrismShowcase* Showcase = CreateWidget<UPrismShowcase>(Player, ShowcaseClass);
	Showcase->AddToViewport();
	Showcase->ActivateWidget();
	Showcase->OnDeactivated().AddUObject(this, &APrismShowcaseOpener::HandleClosed);
}

void APrismShowcaseOpener::HandleClosed()
{
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, /*bIgnorePlatformRestrictions*/ false);
}
