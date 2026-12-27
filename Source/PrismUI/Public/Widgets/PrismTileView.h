#pragma once

#include "CoreMinimal.h"
#include "CommonTileView.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismScrollStyle.h"
#include "PrismTileView.generated.h"

class SPrismScrollBar;
class SPrismScrollFrame;
class UPrismTheme;

/**
 * CommonUI's Tile View with a Prism scroll bar: a grid of entries, such as an inventory or a character roster.
 *
 * Items, entry widgets, selection, scrolling, navigation and focus are CommonUI's Tile View, unchanged: tiles are
 * made only for what is visible and reused while scrolling. An entry that is a Prism Button (any CommonUI button)
 * shows the view's selection as its Selected state. What Prism adds is the bar and its frame, as on the Prism Scroll
 * Box: a themed track and thumb, beside the tiles or over their edge, edge strips, and scrolling with the right stick.
 */
UCLASS(meta = (DisplayName = "Prism Tile View"))
class PRISMUI_API UPrismTileView : public UCommonTileView, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismTileView(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetStyle(UPrismScrollStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetLook(const FPrismScrollLook& InLook);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetBarVisibility(EPrismScrollBarVisibility InVisibility);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetBarPlacement(EPrismScrollBarPlacement InPlacement);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tile View")
	void SetShowEdgeShadows(bool bInShow);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismScrollLook& GetEffectiveLook() const;

	/** The states the thumb currently shows. */
	EPrismWidgetState GetThumbStateFlags() const;

	TSharedPtr<SPrismScrollBar> GetPrismScrollBar() const { return MyBar; }
	TSharedPtr<SPrismScrollFrame> GetScrollFrame() const { return MyFrame; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UListViewBase
	virtual TSharedRef<STableViewBase> RebuildListWidget() override;

	/**
	 * Resolves the track, the edge strips and the measurements with the current theme and hands them to Slate, with
	 * the bar's placement and the right stick.
	 */
	void ApplyLook();

	/** Resolves the thumb for the current states. bAnimate plays the look's transition. */
	void ApplyThumb(bool bAnimate);

	void HandleBarInteractionChanged();


	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismScrollStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismScrollLook Look;

	/** When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	EPrismScrollBarVisibility BarVisibility = EPrismScrollBarVisibility::WhenNeeded;

	/** Beside the tiles (the view for them gets narrower) or over their edge (it keeps its size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	EPrismScrollBarPlacement BarPlacement = EPrismScrollBarPlacement::Beside;

	/** Beside: space between the tiles and the bar. Overlay: space between the bar and the tiles' edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar", meta = (ClampMin = "0"))
	float BarGap = 4.f;

	/** Strips over the tiles at the edges that have more beyond them. Their look is the style's Edge Shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	bool bShowEdgeShadows = true;

	/**
	 * The gamepad's right stick scrolls the tiles (up and down, or left and right for a horizontal view) while focus is
	 * in the view. It moves the view, not the selection.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Gamepad")
	bool bRightStickScroll = true;

	/** Slate units per second with the stick tilted all the way. The same at any frame rate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Gamepad", meta = (ClampMin = "0", EditCondition = "bRightStickScroll"))
	float RightStickSpeed = 1200.f;


	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismScrollBar> MyBar;
	TSharedPtr<SPrismScrollFrame> MyFrame;
	FPrismThemeBinding ThemeBinding;
};
