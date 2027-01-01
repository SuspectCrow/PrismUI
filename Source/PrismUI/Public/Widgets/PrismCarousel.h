#pragma once

#include "CoreMinimal.h"
#include "Components/PanelWidget.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismCarouselStyle.h"
#include "Styles/PrismNamedStyle.h"
#include "PrismCarousel.generated.h"

class SPrismCarousel;
class UCommonActivatableWidget;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismOnCarouselPageChanged, int32, ActivePage, UWidget*, Page);

/**
 * Pages in one place, one in front at a time: news on a main menu, a character or a map to choose, "how to play".
 *
 * Every child is a page. More pages can come from data: give it an Entry Class and call Set Items. It is as large as
 * its largest page, so the screen around it stays where it is when a page is turned.
 *
 * Left and right go through what is on the page first and turn it when nothing is left that way. At the first and the
 * last page the focus leaves the carousel. The mouse has arrows, dots and the pages that peek from the sides. For
 * buttons of your own, turn Show Arrows off and call Next Page and Previous Page.
 */
UCLASS(meta = (DisplayName = "Prism Carousel"))
class PRISMUI_API UPrismCarousel : public UPanelWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismCarousel(const FObjectInitializer& ObjectInitializer);

	/** Turns to the next page for the player: Auto Advance stops, as with the arrows. Nothing happens at the last page without Wrap. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void NextPage();

	/** Turns to the page before for the player: Auto Advance stops, as with the arrows. Nothing happens at the first page without Wrap. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void PreviousPage();

	/** Shows a page, counted from 0. Before the carousel has been on screen it is there at once. Auto Advance goes on from it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetActivePage(int32 InPage);

	/** The page in front, counted from 0, or -1 while there is none. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Carousel")
	int32 GetActivePage() const;

	/** The widget of the page in front, or nothing. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Carousel")
	UWidget* GetActivePageWidget() const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Carousel")
	int32 GetNumPages() const { return GetChildrenCount(); }

	/**
	 * Makes a page of the Entry Class for each item, after the pages placed by hand. Pages of earlier items go. Each page
	 * gets its item in the event On List Item Object Set, as a row of a Prism List View does.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetItems(const TArray<UObject*>& InItems);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Carousel")
	TArray<UObject*> GetItems() const { return ObjectPtrDecay(Items); }

	/** The widget made for each item, from the next Set Items on. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetEntryClass(TSubclassOf<UUserWidget> InClass) { EntryClass = InClass; }

	/** How much of the pages beside the active one shows, in Slate units. 0: the active page takes the whole width. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetPeek(float InPeek);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetWrap(bool bInWrap);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetShowArrows(bool bInShow);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetShowDots(bool bInShow);

	/** Seconds each page stays before the next one comes, 0 for never. It starts again even if the player had stopped it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetAutoAdvance(float Seconds);

	/** Whether pages turn by themselves. False once the player has turned one, until the screen opens again. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Carousel")
	bool IsAutoAdvancing() const;

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetStyle(UPrismCarouselStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetStyleName(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetCarouselStyleOptions")) FName InName);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetLook(const FPrismCarouselLook& InLook);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Carousel")
	void SetThemeOverride(UPrismTheme* InTheme);

	/** The look in use: the Style's, the theme's by name, or its own. */
	const FPrismCarouselLook& GetEffectiveLook() const;

	/** Another page came to the front, whoever asked for it. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Carousel")
	FPrismOnCarouselPageChanged OnPageChanged;

	/** For tests and tools. */
	TSharedPtr<SPrismCarousel> GetSlateCarousel() const { return MyCarousel; }

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
	virtual void OnDescendantSelectedByDesigner(UWidget* DescendantWidget) override;
	virtual void OnDescendantDeselectedByDesigner(UWidget* DescendantWidget) override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

	/** The page in front, counted from 0. In the designer, selecting something on a page shows that page. A view model can bind to it both ways. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetActivePage", BlueprintSetter = "SetActivePage", Category = "Carousel", meta = (ClampMin = "0"))
	int32 ActivePage = 0;

	/** How much of the pages beside the active one shows, in Slate units. 0: the active page takes the whole width. At most a third of it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carousel", meta = (ClampMin = "0", UIMax = "200"))
	float Peek = 0.f;

	/** The first page follows the last. The focus then stays inside with left and right, and leaves with up and down only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carousel")
	bool bWrap = false;

	/** The arrow buttons for the mouse. They never take the focus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carousel")
	bool bShowArrows = true;

	/** The dots under the pages, one for each. They can be clicked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carousel")
	bool bShowDots = true;

	/**
	 * Seconds each page stays before the next one comes; after the last comes the first. 0: off. It waits while the
	 * pointer is over it, the focus is inside or the screen is not in front, and stops when the player turns a page,
	 * until the screen opens again.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carousel", meta = (ClampMin = "0", UIMax = "15", Units = "s"))
	float AutoAdvance = 0.f;

	/** The widget Set Items makes for each item. It must implement User Object List Entry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Carousel", meta = (MustImplement = "/Script/UMG.UserObjectListEntry"))
	TSubclassOf<UUserWidget> EntryClass;

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismCarouselStyle> Style;

	/**
	 * A style the theme has by this name (its Styles list), so another theme can give the carousel another design. None, or a
	 * name the theme does not have: the theme's Carousel.Default while the Look below is unchanged, or else the Look. Not used
	 * while a Style is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetCarouselStyleOptions"))
	FName StyleName;

	/** This carousel's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismCarouselLook Look;

	/** A theme for the carousel and everything on its pages. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

private:
	/** The page to show: the active one, or the one the designer works on. */
	int32 GetShownPage() const;
	void HandleTurn(int32 Page, int32 Direction, bool bByPlayer);
	void TurnForPlayer(int32 Step);
	void ShowPage(int32 Page, int32 Direction);

	/** Tells listeners when the page in front is not the one they last heard of. */
	void NotifyPage();

	/** Finds the style and shows everything again. */
	void RefreshStyle();
	void RefreshLook(bool bAnimate);

	/** Finds the screen around it, to hear when it opens again. */
	void FindScreen();
	void ForgetScreen();
	void HandleScreenActivated();
	/** Whether that screen is in front, so the time may go on. */
	bool CanAdvance();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Items;

	/** The pages made for the items. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWidget>> ItemPages;

	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** The slots in the order of the Slate pages: a removed slot no longer knows its place. */
	TArray<TWeakObjectPtr<UPanelSlot>> PageSlots;

	TWeakObjectPtr<UCommonActivatableWidget> Screen;

	/** The page listeners last heard of. */
	TWeakObjectPtr<UWidget> NotifiedPage;
	int32 NotifiedIndex = INDEX_NONE;
	/** Pages come and go together: listeners hear the outcome only. */
	bool bChangingPages = false;
	/** The designer is working on something on this page. */
	int32 DesignerPage = INDEX_NONE;

	TSharedPtr<SPrismCarousel> MyCarousel;
	FPrismThemeBinding ThemeBinding;
};
