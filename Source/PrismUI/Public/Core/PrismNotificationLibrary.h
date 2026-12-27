#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PrismNotificationLibrary.generated.h"

class APlayerController;

/** Notifications from a Blueprint graph (see Prism Notification Subsystem). */
UCLASS()
class PRISMUI_API UPrismNotificationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Tells the player something in a corner of the screen, without stopping them or taking input. It appears in the
	 * Prism Toast Host on screen, or in the top right corner of the viewport when there is none.
	 *
	 * @param Title          The heading. Empty hides it.
	 * @param Body           The message, in rich text: theme tags work. Empty hides it.
	 * @param Kind           Its colour, sound and icon.
	 * @param Id             A name for it. Showing another one with the same Id changes this one in place ("Downloading
	 *                       40%") and starts its time again.
	 * @param Icon           An icon of the theme for this one. None uses the kind's.
	 * @param Duration       Seconds on screen, in real time. 0 uses the theme's Duration.Notification.
	 * @param bUntilRemoved  It stays until Remove Prism Notification, or until one with the same Id takes its place.
	 * @param Priority       Higher ones are shown first, and take the place of lower ones when there is no room.
	 * @param OwningPlayer   Whose notification it is. Empty uses the first local player.
	 * @return               Its Id: the one given, or one made for it.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Prism UI|Notification", meta = (WorldContext = "WorldContextObject", DisplayName = "Show Prism Notification",
		AdvancedDisplay = "Icon,Duration,bUntilRemoved,Priority,OwningPlayer"))
	static FName ShowPrismNotification(const UObject* WorldContextObject, FText Title, FText Body, EPrismNotificationKind Kind, FName Id,
		UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions")) FName Icon, float Duration = 0.f, bool bUntilRemoved = false, int32 Priority = 0,
		APlayerController* OwningPlayer = nullptr);

	/** Takes a notification away, shown or waiting. Returns false when there is none with that Id. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Prism UI|Notification", meta = (WorldContext = "WorldContextObject", AdvancedDisplay = "OwningPlayer"))
	static bool RemovePrismNotification(const UObject* WorldContextObject, FName Id, APlayerController* OwningPlayer = nullptr);

	/** Takes every notification of a player away, shown and waiting. */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "Prism UI|Notification", meta = (WorldContext = "WorldContextObject", AdvancedDisplay = "OwningPlayer"))
	static void RemoveAllPrismNotifications(const UObject* WorldContextObject, APlayerController* OwningPlayer = nullptr);
};
