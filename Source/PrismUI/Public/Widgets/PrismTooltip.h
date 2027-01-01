#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ContentWidget.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismNamedStyle.h"
#include "Styling/SlateBrush.h"
#include "PrismTooltip.generated.h"

class SPrismTooltipTrigger;
class UImage;
class UPrismText;
class UPrismShape;
class UPrismTooltipPresenter;
class UPrismTooltipStyle;
class UHorizontalBoxSlot;

/** What a tooltip says. A custom tooltip class may use all of it, part of it or none. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTooltipContent
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip", meta = (MultiLine = "true"))
	FText Body;

	/** A short line under the body, for example which button does what. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FText Hint;

	/** An icon or image beside the text. A brush without an image shows nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltip")
	FSlateBrush Icon;

	bool IsEmpty() const { return Title.IsEmpty() && Body.IsEmpty() && Hint.IsEmpty() && Icon.GetResourceObject() == nullptr; }
};

/**
 * The widget a tooltip shows. As it is, it is a small panel with an icon, a title, a body and a hint line.
 *
 * A Prism Tooltip Style asset changes its colours, texts and sizes and gives it an arrow.
 *
 * For a different layout make a Blueprint from it: name Prism Text widgets "TitleText", "BodyText" and "HintText" and
 * an Image "IconImage" to have them filled in (each is optional), or implement On Content Changed and lay out
 * anything you like. One Blueprint then serves as the tooltip template for every Prism Tooltip Area that names it.
 */
UCLASS(meta = (DisplayName = "Prism Tooltip"))
class PRISMUI_API UPrismTooltipWidget : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/**
	 * The widget this tooltip belongs to. The tooltip sits on the viewport, outside that widget's tree, and takes its
	 * theme from there: a theme override on the area or around it, and its player's theme.
	 */
	void SetThemeParent(const UWidget* InThemeParent) { ThemeParent = InThemeParent; }

	//~ IPrismThemedWidget
	virtual const UWidget* GetThemeParent() const override { return ThemeParent.Get(); }
	// The texts and shapes inside are registered themselves and follow theme changes on their own.
	virtual void HandleThemeChanged() override {}

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tooltip")
	void SetContent(const FPrismTooltipContent& InContent);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Tooltip")
	const FPrismTooltipContent& GetContent() const { return Content; }

	/**
	 * Uses a style asset, or else the style the theme has by this name. With neither the built-in tooltip has the theme's
	 * Tooltip.Default, or else its built-in look, and a Blueprint keeps its own.
	 */
	void SetStyle(UPrismTooltipStyle* InStyle, FName InStyleName);

	/** The style in use, or null. */
	const UPrismTooltipStyle* GetActiveStyle() const;

	/** Makes room for the style's arrow on the side that faces the widget. Placement is the side the tooltip is on. */
	void ReserveArrow(EPrismTooltipPlacement Placement);

	/** Points the arrow from this place along the panel's side (in the tooltip's units, from its left or top edge). */
	void PointArrow(EPrismTooltipPlacement Placement, float Along);

	/** Whether the style draws an arrow for a tooltip on this side. */
	bool HasArrow(EPrismTooltipPlacement Placement) const;

	float GetArrowPosition() const { return ArrowAlong; }

	/** Called after the content was set, for tooltips with a layout of their own. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Prism UI|Tooltip")
	void OnContentChanged(const FPrismTooltipContent& NewContent);

	UPrismText* GetTitleText() const { return TitleText; }
	UPrismText* GetBodyText() const { return BodyText; }
	UPrismText* GetHintText() const { return HintText; }
	UPrismShape* GetPanel() const { return TooltipPanel; }

	//~ UUserWidget
	virtual bool Initialize() override;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** Builds the widget tree of a tooltip that has no Blueprint. */
	void BuildDefaultWidgetTree();

	/** Puts a style's look on the parts there are. */
	void ApplyStyle(const UPrismTooltipStyle& InStyle);

	/** The ground of the tooltip. The arrow stands on its edge, so a design without one has no arrow. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismShape> TooltipPanel;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> TitleText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> BodyText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> HintText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UImage> IconImage;

	TWeakObjectPtr<const UWidget> ThemeParent;

	UPROPERTY(BlueprintReadOnly, Category = "Prism")
	FPrismTooltipContent Content;

private:
	UPROPERTY(Transient)
	TObjectPtr<UPrismTooltipStyle> Style;

	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** The widget's own padding, before the arrow's room is added to it. */
	TOptional<FMargin> PaddingWithoutArrow;
	EPrismTooltipPlacement ArrowPlacement = EPrismTooltipPlacement::Cursor;
	float ArrowAlong = 0.f;
};

/**
 * Gives the widget inside it a tooltip.
 *
 * The tooltip appears after a delay when the pointer rests on the content or when keyboard or gamepad focus moves
 * into it, and goes away when that ends. It is placed beside the content (or follows the pointer), moves to the
 * other side when there is no room, and is kept inside the screen.
 *
 * The tooltip is shown on top of the screen and never takes input or focus: it cannot get in the way of clicks or of
 * CommonUI's input routing.
 *
 * In a Widget Blueprint the Prism Tooltip component (Add Component) does the same without a widget around the content.
 */
UCLASS(meta = (DisplayName = "Prism Tooltip Area"))
class PRISMUI_API UPrismTooltipArea : public UContentWidget
{
	GENERATED_BODY()

public:
	UPrismTooltipArea(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tooltip")
	void SetTooltipContent(const FPrismTooltipContent& InContent);

	/** Shows the tooltip now, without waiting for the delay. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tooltip")
	void ShowTooltip();

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tooltip")
	void HideTooltip();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Tooltip")
	bool IsTooltipVisible() const;

	/** The tooltip widget, once it has been shown for the first time. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Tooltip")
	UPrismTooltipWidget* GetTooltipWidget() const;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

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

	/** The side of the content the tooltip appears on, or Cursor to follow the pointer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	EPrismTooltipPlacement Placement = EPrismTooltipPlacement::Top;

	/** Whether the tooltip starts where the content starts, is centred on it, or ends where it ends. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (EditCondition = "Placement != EPrismTooltipPlacement::Cursor"))
	EPrismTooltipAlignment Alignment = EPrismTooltipAlignment::Center;

	/** Space between the content (or the pointer) and the tooltip. */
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

	/** Also show the tooltip when keyboard or gamepad focus moves into the content. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip")
	bool bShowOnFocus = true;

	/** Drawn above everything else the screen adds to the viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", AdvancedDisplay)
	int32 ZOrder = 10000;

private:
	/** Hands the properties above to the presenter. */
	void ApplySettings();

	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UPrismTooltipPresenter> Presenter;

	TSharedPtr<SPrismTooltipTrigger> MyTrigger;
};
