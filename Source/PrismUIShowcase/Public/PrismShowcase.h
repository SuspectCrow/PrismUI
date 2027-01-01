#pragma once

#include "CoreMinimal.h"
#include "CommonActivatableWidget.h"
#include "PrismShowcase.generated.h"

class UCommonButtonBase;
class UInputAction;
class UPrismSelect;
class UPrismStepper;
class UPrismSwitch;
class UPrismTabBar;
class UPrismText;
class UPrismTheme;
class UScrollBox;

/** One entry of the showcase's page list. */
USTRUCT(BlueprintType)
struct FPrismShowcasePageEntry
{
	GENERATED_BODY()

	/** What the page list and the page's title say. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism Showcase")
	FText Name;

	/** Made when the page is opened for the first time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism Showcase")
	TSoftClassPtr<UUserWidget> Widget;
};

/**
 * Every Prism element in one widget: a list of pages on the left, and on top the theme, the text size and reduced motion,
 * which change all of it at once. A Blueprint holds the layout and the list of pages.
 *
 * To see it, open the map L_PrismShowcase and press Play. The three settings are the whole game's, so closing the showcase
 * gives back the values it found.
 */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase"))
class PRISMUISHOWCASE_API UPrismShowcase : public UCommonActivatableWidget
{
	GENERATED_BODY()

public:
	UPrismShowcase(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<FPrismShowcasePageEntry> Pages;

	/** The themes to choose from, by their Display Name. The first one is active to begin with. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<TSoftObjectPtr<UPrismTheme>> Themes;

	/** The text sizes to choose from: 1 is the theme's own. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<float> TextSizes = { 0.75f, 1.f, 1.25f, 1.5f };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TObjectPtr<UInputAction> PreviousPageAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TObjectPtr<UInputAction> NextPageAction;

	UFUNCTION(BlueprintCallable, Category = "Prism Showcase")
	void ShowPage(int32 Index);

	/** The page on screen, or null. */
	UUserWidget* GetPage() const;

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	//~ UCommonActivatableWidget
	virtual TOptional<FUIInputConfig> GetDesiredInputConfig() const override;
	virtual UWidget* NativeGetDesiredFocusTarget() const override;

	UPROPERTY(BlueprintReadOnly, Category = "Prism Showcase", meta = (BindWidget))
	TObjectPtr<UPrismTabBar> PageTabs;

	UPROPERTY(BlueprintReadOnly, Category = "Prism Showcase", meta = (BindWidget))
	TObjectPtr<UPrismText> PageTitle;

	/** Holds the open page. */
	UPROPERTY(BlueprintReadOnly, Category = "Prism Showcase", meta = (BindWidget))
	TObjectPtr<UScrollBox> PageScroll;

	UPROPERTY(BlueprintReadOnly, Category = "Prism Showcase", meta = (BindWidget))
	TObjectPtr<UPrismSelect> ThemeSelect;

	UPROPERTY(BlueprintReadOnly, Category = "Prism Showcase", meta = (BindWidget))
	TObjectPtr<UPrismStepper> TextSizeStepper;

	UPROPERTY(BlueprintReadOnly, Category = "Prism Showcase", meta = (BindWidget))
	TObjectPtr<UPrismSwitch> ReducedMotionSwitch;

private:
	void FillPageTabs();
	void FillSettings();
	void SetUpNavigation();

	UFUNCTION()
	void HandlePageSelected(int32 Index, UCommonButtonBase* Tab);

	UFUNCTION()
	void HandleThemeSelected(UObject* Item, bool bIsSelected);

	UFUNCTION()
	void HandleTextSizeSelected(int32 Index, UObject* Item);

	/** Where the arrow keys go from the edge of the page list, the page or the settings. Into a page: see FindFirstControl. */
	UFUNCTION()
	UWidget* GetNextPart(EUINavigation Direction);

	/** The first thing of the page that takes the focus. A Slate widget: a link in a Prism Rich Text has no widget of its own. */
	TSharedPtr<SWidget> FindFirstControl() const;

	void HandleReducedMotionChanged(bool bReduced);
	void HandlePreviousPage();
	void HandleNextPage();

	/** The pages opened so far, by their place in Pages: coming back to one finds it as it was left. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> OpenedPages;

	// What the game had before the showcase.
	UPROPERTY(Transient)
	TObjectPtr<UPrismTheme> ThemeBefore;

	float TextScaleBefore = 1.f;
	bool bReducedMotionBefore = false;
};
