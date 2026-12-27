#include "Core/PrismNotificationLibrary.h"

#include "Core/PrismNotificationSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PrismUIModule.h"

namespace PrismNotificationLibraryPrivate
{
	UPrismNotificationSubsystem* FindNotifications(const UObject* WorldContextObject, const APlayerController* OwningPlayer, const TCHAR* Function)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
		const ULocalPlayer* Player = OwningPlayer ? OwningPlayer->GetLocalPlayer() : World ? World->GetFirstLocalPlayerFromController() : nullptr;
		UPrismNotificationSubsystem* Notifications = UPrismNotificationSubsystem::Get(Player);
		if (!Notifications)
		{
			UE_LOG(LogPrismUI, Warning, TEXT("[Notification] %s Result=NoLocalPlayer: notifications are for players on this machine"), Function);
		}
		return Notifications;
	}
}

FName UPrismNotificationLibrary::ShowPrismNotification(const UObject* WorldContextObject, FText Title, FText Body, EPrismNotificationKind Kind, FName Id,
	FName Icon, float Duration, bool bUntilRemoved, int32 Priority, APlayerController* OwningPlayer)
{
	UPrismNotificationSubsystem* Notifications = PrismNotificationLibraryPrivate::FindNotifications(WorldContextObject, OwningPlayer, TEXT("Show"));
	if (!Notifications)
	{
		return NAME_None;
	}
	FPrismNotification Notification;
	Notification.Id = Id;
	Notification.Title = MoveTemp(Title);
	Notification.Body = MoveTemp(Body);
	Notification.Kind = Kind;
	Notification.Icon = Icon;
	Notification.Duration = Duration;
	Notification.bUntilRemoved = bUntilRemoved;
	Notification.Priority = Priority;
	return Notifications->Show(Notification);
}

bool UPrismNotificationLibrary::RemovePrismNotification(const UObject* WorldContextObject, FName Id, APlayerController* OwningPlayer)
{
	UPrismNotificationSubsystem* Notifications = PrismNotificationLibraryPrivate::FindNotifications(WorldContextObject, OwningPlayer, TEXT("Remove"));
	return Notifications && Notifications->Remove(Id);
}

void UPrismNotificationLibrary::RemoveAllPrismNotifications(const UObject* WorldContextObject, APlayerController* OwningPlayer)
{
	if (UPrismNotificationSubsystem* Notifications = PrismNotificationLibraryPrivate::FindNotifications(WorldContextObject, OwningPlayer, TEXT("RemoveAll")))
	{
		Notifications->RemoveAll();
	}
}
