#pragma once

#include "CoreMinimal.h"
#include "Widgets/PrismTooltip.h"
#include "PrismTooltipPresenter.generated.h"

class FActiveTimerHandle;
class SWidget;

/** What a tooltip says and how it behaves. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTooltipSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	FPrismTooltipContent Content;

	/** A tooltip with a layout of its own. Empty uses the built-in Prism Tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	TSubclassOf<UPrismTooltipWidget> TooltipClass;

	/** The tooltip's design: colours, texts, sizes, an arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	TObjectPtr<UPrismTooltipStyle> Style;

	/**
	 * A design the theme has by this name (its Styles list). None, or a name the theme does not have:
	 * the theme's Tooltip.Default, or else the built-in design. A Tooltip Class keeps its own design.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetTooltipStyleOptions"))
	FName StyleName;

	/** The side of the widget the tooltip appears on, or Cursor to follow the pointer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	EPrismTooltipPlacement Placement = EPrismTooltipPlacement::Top;

	/** Whether the tooltip starts where the widget starts, is centred on it, or ends where it ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (EditCondition = "Placement != EPrismTooltipPlacement::Cursor"))
	EPrismTooltipAlignment Alignment = EPrismTooltipAlignment::Center;

	/** Space between the widget (or the pointer) and the tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (ClampMin = "0"))
	float Offset = 8.f;

	/** Seconds the pointer or the focus has to stay before the tooltip appears. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (ClampMin = "0"))
	float ShowDelay = 0.3f;

	/** Seconds the tooltip stays. 0 keeps it for as long as the pointer or the focus is there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (ClampMin = "0"))
	float Duration = 0.f;

	/** Seconds the tooltip takes to fade in. 0 shows it at once. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (ClampMin = "0"))
	float FadeInTime = 0.1f;

	/** Also show the tooltip when keyboard or gamepad focus moves into the widget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	bool bShowOnFocus = true;

	/** Drawn above everything else the screen adds to the viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", AdvancedDisplay)
	int32 ZOrder = 10000;
};

/**
 * Shows a tooltip for one widget: the behaviour that Prism Tooltip Area and the Prism Tooltip component share.
 *
 * Its owner tells it when the pointer or the focus comes to the widget and goes; the delay, the place, the fade and the
 * time follow from there. The tooltip goes away with the widget's Slate widget, however that went.
 */
UCLASS(Transient)
class PRISMUI_API UPrismTooltipPresenter : public UObject
{
	GENERATED_BODY()

public:
	/** Host is the widget the tooltip belongs to: its player, world and theme. The tooltip is placed beside Source. */
	void Attach(UWidget& InHost, const TSharedRef<SWidget>& InSource);

	/**
	 * Keeps the tooltip off a widget around the source, such as the panel a row is in: beside the source, but past this
	 * widget's edge. Null: only the source counts.
	 */
	void SetKeepClearOf(const TSharedPtr<SWidget>& InSurrounding) { Surrounding = InSurrounding; }

	/** The pointer came to the widget or left it. */
	void SetHovered(bool bInHovered);
	/** Focus moved into the widget, out of it or inside it. It counts when it would show a focus ring, never for a click. */
	void SetFocus(bool bWithin, EFocusCause Cause);

	/** A tooltip on screen takes the new content and place at once, and goes away when there is nothing left to say. */
	void SetSettings(const FPrismTooltipSettings& InSettings);
	const FPrismTooltipSettings& GetSettings() const { return Settings; }

	/** Shows the tooltip now, without waiting for the delay. */
	void Show();
	void Hide();
	bool IsShown() const { return bShown; }

	/** The tooltip widget, once it has been shown for the first time. */
	UPrismTooltipWidget* GetTooltip() const { return Tooltip; }

	/** Hides the tooltip and lets go of it, for a widget that gives up its Slate widgets. */
	void Release();

	/**
	 * Where a tooltip goes. Anchor is the content's rectangle (for Cursor placement: the pointer's position as an
	 * empty rectangle), all in the same units as the screen size. The preferred side is used when the tooltip fits
	 * there; otherwise the opposite side; and in any case the result is moved to lie inside the screen.
	 */
	static FVector2D ComputeTooltipPosition(const FBox2D& Anchor, FVector2D TooltipSize, FVector2D ScreenSize, EPrismTooltipPlacement Placement, float Offset, EPrismTooltipPlacement& OutPlacement, EPrismTooltipAlignment Alignment = EPrismTooltipAlignment::Center);

	/** The source's rectangle, reaching to the edges of the one around it on the axis the placement moves the tooltip on. */
	static FBox2D ReachEdges(const FBox2D& Source, const FBox2D& Around, EPrismTooltipPlacement Placement);

private:
	void HandleSourceDestroyed();

	/** Starts the delay, or shows at once when there is none. */
	void RequestShow(bool bFromFocus);
	void UpdatePosition();
	void CancelTimers();

	UPROPERTY(Transient)
	FPrismTooltipSettings Settings;

	UPROPERTY(Transient)
	TObjectPtr<UPrismTooltipWidget> Tooltip;

	TWeakObjectPtr<UWidget> Host;

	/** Weak: held here it would live on after its screen is gone. The timers run on it. */
	TWeakPtr<SWidget> Source;
	TWeakPtr<SWidget> Surrounding;

	TWeakPtr<FActiveTimerHandle> ShowTimer;
	TWeakPtr<FActiveTimerHandle> HideTimer;
	TWeakPtr<FActiveTimerHandle> FadeTimer;
	TWeakPtr<FActiveTimerHandle> FollowTimer;
	/** Where the tooltip that follows the pointer was placed last. */
	FVector2D FollowedPosition = FVector2D::ZeroVector;
	float FadeElapsed = 0.f;
	bool bHovered = false;
	bool bFocused = false;
	bool bShown = false;
	/** The tooltip was asked for by focus, so it is placed beside the content even when Placement is Cursor. */
	bool bShownForFocus = false;
};
