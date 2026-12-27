#include "Core/PrismNotificationSubsystem.h"

#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Core/PrismUISettings.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "PrismUIModule.h"
#include "Widgets/PrismToastHost.h"

namespace PrismNotificationPrivate
{
	/**
	 * The most time one frame can take from a notification. A long hitch (a level that loads) is not time the player saw
	 * it for.
	 */
	constexpr double LongestStep = 0.25;
}

UPrismNotificationSubsystem* UPrismNotificationSubsystem::Get(const ULocalPlayer* Player)
{
	return Player ? Player->GetSubsystem<UPrismNotificationSubsystem>() : nullptr;
}

void UPrismNotificationSubsystem::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	Ticker.Reset();
	HideViewportHost();
	ViewportHost = nullptr;
	Super::Deinitialize();
}

FName UPrismNotificationSubsystem::Show(const FPrismNotification& Notification)
{
	const FName Id = Queue.Add(Notification);
	UE_LOG(LogPrismUI, Verbose, TEXT("[Notification] Show Id=%s Kind=%s Priority=%d Title=\"%s\" Count=%d"), *Id.ToString(),
		*UEnum::GetValueAsString(Notification.Kind), Notification.Priority, *Notification.Title.ToString(), Queue.Num());
	Wake();
	return Id;
}

bool UPrismNotificationSubsystem::Remove(FName Id)
{
	return Queue.Remove(Id);
}

void UPrismNotificationSubsystem::RemoveAll()
{
	Queue.Reset();
}

void UPrismNotificationSubsystem::AddHost(UPrismToastHost& Host)
{
	if (&Host != ViewportHost)
	{
		Hosts.Remove(&Host);
		Hosts.Add(&Host);
	}
}

void UPrismNotificationSubsystem::RemoveHost(UPrismToastHost& Host)
{
	Hosts.Remove(&Host);
}

void UPrismNotificationSubsystem::Wake()
{
	if (!Ticker.IsValid())
	{
		// Real time from the engine's ticker: the world's clock stops with the game's pause. What is shown this frame
		// comes on together, so several notifications at once make one sound.
		LastUpdate = FPlatformTime::Seconds();
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
		{
			const double Now = FPlatformTime::Seconds();
			const float DeltaSeconds = static_cast<float>(FMath::Clamp(Now - LastUpdate, 0.0, PrismNotificationPrivate::LongestStep));
			LastUpdate = Now;
			if (Update(DeltaSeconds))
			{
				return true;
			}
			Ticker.Reset();
			return false;
		}));
	}
}

bool UPrismNotificationSubsystem::Update(float DeltaSeconds)
{
	UPrismToastHost* Host = FindHost();
	UPrismToastHost* LastHost = CurrentHost.Get();
	CurrentHost = Host;
	if (LastHost && LastHost != Host)
	{
		LastHost->Clear();
	}
	if (Host != ViewportHost)
	{
		HideViewportHost();
	}
	if (!Host)
	{
		return Queue.Num() > 0;
	}

	const float DefaultDuration = FPrismScalar(FName(TEXT("Duration.Notification")), 5.f).Resolve(FPrismThemeRegistry::ResolveTheme(Host));
	// The same notifications in another place are not new ones: they are there at once.
	const bool bMoved = LastHost && LastHost != Host;
	Host->ShowNotifications(Queue.Advance(DeltaSeconds, Host->GetMaxToasts(), DefaultDuration), DeltaSeconds, !bMoved);
	if (Queue.Num() > 0 || Host->HasToasts())
	{
		return true;
	}
	CurrentHost.Reset();
	HideViewportHost();
	return false;
}

UPrismToastHost* UPrismNotificationSubsystem::FindHost()
{
	Hosts.RemoveAll([](const TWeakObjectPtr<UPrismToastHost>& Host) { return !Host.IsValid(); });
	for (int32 Index = Hosts.Num() - 1; Index >= 0; --Index)
	{
		if (Hosts[Index]->IsOnScreen())
		{
			return Hosts[Index].Get();
		}
	}
	return ShowViewportHost();
}

UPrismToastHost* UPrismNotificationSubsystem::ShowViewportHost()
{
	const ULocalPlayer* Player = GetLocalPlayer();
	APlayerController* Controller = Player ? Player->GetPlayerController(Player->GetWorld()) : nullptr;
	if (!Controller || !Controller->GetWorld()->GetGameViewport())
	{
		return nullptr;
	}
	if (!ViewportHost || ViewportHost->GetOwningPlayer() != Controller)
	{
		// The first one, or one that still belongs to a level that is gone.
		HideViewportHost();
		ViewportHost = CreateWidget<UPrismToastHost>(Controller);
	}
	if (!ViewportHost->IsInViewport())
	{
		ViewportHost->AddToViewport(GetDefault<UPrismUISettings>()->NotificationZOrder);
		UE_LOG(LogPrismUI, Verbose, TEXT("[Notification] Host Result=Viewport: no Prism Toast Host is on screen"));
	}
	// On the viewport, over the player's part of it: a player's own screen is drawn under every widget on the viewport.
	const FVector2D End = Player->Origin + Player->Size;
	ViewportHost->SetAnchorsInViewport(FAnchors(Player->Origin.X, Player->Origin.Y, End.X, End.Y));
	return ViewportHost;
}

void UPrismNotificationSubsystem::HideViewportHost()
{
	if (ViewportHost && ViewportHost->IsInViewport())
	{
		ViewportHost->RemoveFromParent();
	}
}
