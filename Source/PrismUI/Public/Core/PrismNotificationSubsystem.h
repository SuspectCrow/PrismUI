#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Core/PrismNotification.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "PrismNotificationSubsystem.generated.h"

class ULocalPlayer;
class UPrismToastHost;

/**
 * The notifications of one local player: which are shown, for how long, and where.
 *
 * They appear in the newest Prism Toast Host on screen. Without one, a host is put on the viewport for as long as there
 * is something to show. They outlive a level change: with no place to appear, time stands still for them.
 *
 * From a Blueprint, use the Show Prism Notification node.
 */
UCLASS()
class PRISMUI_API UPrismNotificationSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	/** The player's notifications. Null without a player. */
	static UPrismNotificationSubsystem* Get(const ULocalPlayer* Player);

	/** Shows a notification from the next frame on, or changes the one with the same Id. Returns its Id. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	FName Show(const FPrismNotification& Notification);

	/** Takes one away, shown or waiting. Returns false when there is none with that Id. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	bool Remove(FName Id);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void RemoveAll();

	/** Whether one with this Id is shown or waiting. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Notification")
	bool HasNotification(FName Id) const { return Queue.Find(Id) != nullptr; }

	/** A host calls these as it comes and goes. */
	void AddHost(UPrismToastHost& Host);
	void RemoveHost(UPrismToastHost& Host);

	/** The host that shows the notifications now, or null. */
	UPrismToastHost* GetCurrentHost() const { return CurrentHost.Get(); }

	//~ USubsystem
	virtual void Deinitialize() override;

private:
	/** Shows and moves on what there is. Returns false once there is nothing left to do. */
	bool Update(float DeltaSeconds);

	/** Starts the updates, once a frame until there is nothing to show. */
	void Wake();

	/** The newest host on screen, or else the one on the viewport, made when needed. Null when there is no place yet. */
	UPrismToastHost* FindHost();
	UPrismToastHost* ShowViewportHost();
	void HideViewportHost();

	FPrismNotificationQueue Queue;

	/** The hosts the game placed, the newest last. */
	TArray<TWeakObjectPtr<UPrismToastHost>> Hosts;
	TWeakObjectPtr<UPrismToastHost> CurrentHost;

	/** The host of our own, on the viewport only while it is used. Kept with its toasts for the next notification. */
	UPROPERTY(Transient)
	TObjectPtr<UPrismToastHost> ViewportHost;

	FTSTicker::FDelegateHandle Ticker;
	double LastUpdate = 0.0;

	friend struct FPrismNotificationTestAccess;
};
