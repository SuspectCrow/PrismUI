#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismNotification.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismToastStyle.h"
#include "PrismToast.generated.h"

class UPrismIcon;
class UPrismProgressBar;
class UPrismRichText;
class UPrismShape;
class UPrismText;

/**
 * One notification on the screen: a strip in its kind's colour, an icon, a title, a body in rich text (theme tags
 * work) and a bar that runs out with its time. It takes no clicks and no focus.
 *
 * A Prism Toast Host makes these; the Show Prism Notification node fills them. As it is, it builds a ready layout. For
 * a design of your own make a Blueprint from it and set it as the host's Toast Class. Name a Prism Text "TitleText", a
 * Prism Rich Text "BodyText", a Prism Icon "Icon", a Prism Progress Bar "TimeBar" and Prism Shapes "Strip" and "Panel"
 * to have them filled in and styled by the look (Style or Look); each is optional. For anything else, implement On
 * Notification Changed. A new Blueprint starts with the ready layout.
 */
UCLASS(meta = (DisplayName = "Prism Toast"))
class PRISMUI_API UPrismToast : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismToast(const FObjectInitializer& ObjectInitializer);

	/** What it shows. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetNotification(const FPrismNotification& InNotification);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Notification")
	const FPrismNotification& GetNotification() const { return Notification; }

	/** Called after the notification was set or changed, for toasts with a layout of their own. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Prism UI|Notification")
	void OnNotificationChanged(const FPrismNotification& NewNotification);

	/** Shows how much of its time is left, from 1 to 0. Below 0 there is no time to show and the bar is hidden. */
	void SetTimeLeftShare(float Share);

	/** Uses a style asset for the toast's design. Null returns to the Look below. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetStyle(UPrismToastStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Notification")
	void SetLook(const FPrismToastLook& InLook);

	/** The look in use: the style asset's, or the widget's own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Notification")
	const FPrismToastLook& GetEffectiveLook() const;

	/** The host's sound for it: its kind's. */
	FName GetSound() const { return GetEffectiveLook().GetKind(Notification.Kind).Sound; }

	/**
	 * Fades in from nothing, or out from where it is now, sliding along Direction: a unit vector towards the edge of the
	 * screen it comes from. Without Animate it is there, or gone, at once. Returns how it moves, for whoever makes room
	 * for it.
	 */
	FPrismResolvedTransition StartMotion(bool bIn, const FVector2D& Direction, bool bAnimate = true);

	/** Moves the fade on by DeltaSeconds; its host calls it every frame. Returns true when it is over. */
	bool AdvanceMotion(float DeltaSeconds);

	/** 0 gone, 1 fully there. */
	float GetMotionProgress() const { return MotionProgress; }

	UPrismShape* GetPanel() const { return Panel; }
	UPrismShape* GetStrip() const { return Strip; }
	UPrismIcon* GetIconWidget() const { return Icon; }
	UPrismText* GetTitleText() const { return TitleText; }
	UPrismRichText* GetBodyText() const { return BodyText; }
	UPrismProgressBar* GetTimeBar() const { return TimeBar; }

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override { ApplyLook(); }

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Builds the layout of a toast that has no Blueprint. */
	void BuildDefaultWidgetTree();

	/** Fills the parts it knows by name from the notification. */
	void ApplyNotification();

	/** Applies the look to the parts it knows by name, built by the class or in a Blueprint. */
	void ApplyLook();
	void ApplyMotionProgress();

	/** The toast's design as an asset. When set, it replaces the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismToastStyle> Style;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr"))
	FPrismToastLook Look;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> Panel;

	/** A strip in the kind's colour. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> Strip;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIcon> Icon;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> TitleText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismRichText> BodyText;

	/** Runs out with the notification's time. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismProgressBar> TimeBar;

private:
	FPrismNotification Notification;
	FPrismThemeBinding ThemeBinding;

	float TimeLeftShare = 1.f;

	FPrismResolvedTransition Motion;
	FVector2D MotionDirection = FVector2D::ZeroVector;
	bool bMotionIn = true;
	float MotionProgress = 1.f;
	float MotionStartProgress = 1.f;
	float MotionElapsed = 0.f;
};
