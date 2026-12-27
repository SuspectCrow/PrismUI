#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismSpinnerStyle.h"
#include "PrismSpinner.generated.h"

class SPrismSpinner;
class UPrismTheme;

/**
 * A busy indicator for work of unknown length: a turning ring, or three dots lighting up in turn.
 *
 * Call Set Active when the work starts and when it ends. Quick work never shows it (Show Delay), and once it has
 * appeared it stays a moment (Min Show Time), so it neither flashes nor flickers. A stopped spinner draws nothing and
 * costs nothing; it keeps its room unless Keep Space When Stopped is off.
 */
UCLASS(meta = (DisplayName = "Prism Spinner"))
class PRISMUI_API UPrismSpinner : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismSpinner(const FObjectInitializer& ObjectInitializer);

	/** Starts (true) or ends (false) the work. The spinner appears and goes by Show Delay and Min Show Time. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Spinner")
	void SetActive(bool bInActive);

	/**
	 * Shows (true) or stops (false) the spinner at once, without Show Delay or Min Show Time: for an owner that times
	 * the work itself, such as a Prism Button that is loading.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Spinner")
	void SetActiveImmediately(bool bInActive);

	/** Whether the work is on: the last value given to Set Active. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Spinner")
	bool IsActive() const { return bActive; }

	/** Whether the spinner is on screen now. False during the show delay; true for a moment after the work ends. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Spinner")
	bool IsShown() const;

	/** On: a stopped spinner keeps its size. Off: it takes no room while stopped. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Spinner")
	void SetKeepSpaceWhenStopped(bool bInKeepSpace);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Spinner")
	void SetStyle(UPrismSpinnerStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Spinner")
	void SetLook(const FPrismSpinnerLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismSpinnerLook& GetEffectiveLook() const;
	TSharedPtr<SPrismSpinner> GetSlateSpinner() const { return MySpinner; }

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
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** Resolves the look with the current theme and hands it to Slate. */
	void ApplyLook();

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismSpinnerStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismSpinnerLook Look;

	/** Whether the work is on. Set it here to show the spinner from the start, and in the designer to preview it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bActive = false;

	/** Seconds of work before the spinner appears. Work that ends sooner never shows it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0", UIMax = "2"))
	float ShowDelay = 0.2f;

	/** Seconds the spinner stays once it has appeared, even if the work ends sooner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior", meta = (ClampMin = "0", UIMax = "2"))
	float MinShowTime = 0.5f;

	/** On: a stopped spinner keeps its size, so nothing around it moves. Off: it takes no room while stopped. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Behavior")
	bool bKeepSpaceWhenStopped = true;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismSpinner> MySpinner;
	FPrismThemeBinding ThemeBinding;
};
