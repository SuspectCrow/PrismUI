#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismNotification.h"
#include "Core/PrismSideTokens.h"
#include "Core/PrismThemeRegistry.h"
#include "PrismToastHost.generated.h"

class SBox;
class SPrismReveal;
class SVerticalBox;
class UPrismToast;
class UPrismToastStyle;

/** A toast on its way in, on screen or on its way out. */
USTRUCT()
struct FPrismToastItem
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UPrismToast> Toast;

	/** Makes room for it: the others move along as it opens and closes. */
	TSharedPtr<SPrismReveal> Reveal;

	FName Id;

	/** The queue entry's change that it shows. */
	uint32 Revision = 0;
	bool bLeaving = false;
};

/**
 * The place where the player's notifications appear: they stack in a corner of the area this widget has. Put one in a
 * HUD, or in the root layout above every screen, stretched over the area to use. The newest one on screen is used.
 * Without one, notifications appear on the viewport in the top right corner.
 *
 * It only shows them: which ones, and for how long, is the Prism Notification Subsystem's. It takes no clicks and no
 * focus.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Prism Toast Host"))
class PRISMUI_API UPrismToastHost : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismToastHost(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetPlacement(EPrismToastPlacement InPlacement);

	/** How many are on screen at once. The rest wait their turn. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetMaxToasts(int32 InMaxToasts) { MaxToasts = FMath::Max(InMaxToasts, 1); }
	int32 GetMaxToasts() const { return MaxToasts; }

	/** Off: a new one appears after the others, which stay where they are. On: at the edge, and the others make room. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetNewestAtEdge(bool bInNewestAtEdge) { bNewestAtEdge = bInNewestAtEdge; }

	/** The toasts' class, from the next one that appears. Null uses Prism Toast itself. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetToastClass(TSubclassOf<UPrismToast> InToastClass);

	/** The design of the toasts. Null leaves each its own, from the next one that appears. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetToastStyle(UPrismToastStyle* InToastStyle);

	/**
	 * Shows these notifications: makes toasts for the new ones, changes the changed ones and lets go of the rest.
	 * Without Animate they are there at once. The subsystem calls this every frame while there is something to show.
	 */
	void ShowNotifications(TConstArrayView<FPrismNotificationQueue::FEntry> Entries, float DeltaSeconds, bool bAnimate = true);

	/** Takes every toast away at once. */
	void Clear();

	/** Whether it has toasts, those on their way out included. */
	bool HasToasts() const { return Items.Num() > 0; }

	/** The toast of a notification, or null. Those on their way out do not count. */
	UPrismToast* FindToast(FName Id) const;

	/** The toasts from top to bottom, those on their way out included. */
	TArray<UPrismToast*> GetToasts() const;

	/** Whether a player could see it: it is in a window, and no widget around it is hidden or keeps it on another page. */
	bool IsOnScreen() const;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Where in its area the notifications stack. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications")
	EPrismToastPlacement Placement = EPrismToastPlacement::TopRight;

	/** Space between the area's edges and the toasts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications")
	FMargin EdgePadding = FMargin(24.f);

	/** A theme number token for each side of Edge Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications")
	FPrismSideTokens EdgePaddingTokens;

	/** Space between two toasts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications", meta = (ClampMin = "0"))
	float Spacing = 8.f;

	/** How many are on screen at once. The rest wait their turn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications", meta = (ClampMin = "1", UIMax = "8"))
	int32 MaxToasts = 3;

	/** Off: a new one appears after the others, which stay where they are. On: at the edge, and the others make room. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications")
	bool bNewestAtEdge = false;

	/** A Blueprint made from Prism Toast, for a design of your own. Empty uses the ready one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications")
	TSubclassOf<UPrismToast> ToastClass;

	/** The toasts' design. Empty leaves each its own Style or Look. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Notifications")
	TObjectPtr<UPrismToastStyle> ToastStyle;

private:
	bool IsAtTop() const;

	/** Towards the edge the toasts come from: the side for a corner, up or down in the middle. */
	FVector2D GetEdgeDirection() const;

	/** Puts the stack in its corner and the spacing on the side away from the edge. */
	void ApplyLayout();

	/** Null when the toast's graph took the host off the screen as it was made. */
	FPrismToastItem* AddToast(FName Id);
	void RemoveItem(int32 Index);

	/** Fills the designer with toasts, so there is something to see and place. */
	void ShowSamples();

	/** From top to bottom. */
	UPROPERTY(Transient)
	TArray<FPrismToastItem> Items;

	/** Toasts that have left, for the next notifications: a game that sends many does not make a widget for each. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrismToast>> SpareToasts;

	TSharedPtr<SBox> MyBox;
	TSharedPtr<SVerticalBox> MyStack;
	FPrismThemeBinding ThemeBinding;
};
