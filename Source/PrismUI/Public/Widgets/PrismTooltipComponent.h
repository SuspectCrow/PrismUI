#pragma once

#include "CoreMinimal.h"
#include "Extensions/UIComponent.h"
#include "Widgets/PrismTooltipPresenter.h"
#include "PrismTooltipComponent.generated.h"

class FWeakWidgetPath;
class FWidgetPath;
struct FFocusEvent;
struct FPointerEvent;

/**
 * Gives the widget it is added to a tooltip: Add Component > Prism Tooltip in the Widget Blueprint's Details panel.
 *
 * It behaves as Prism Tooltip Area does, without a widget of its own in the hierarchy. In the graph it is a variable
 * named after itself and its widget. It is added in the designer only: the engine has no way to add one in the game.
 * Its widget has to notice the pointer: a Prism Text or a Prism Icon needs the Visibility Visible.
 *
 * It listens to its widget's Slate widget and puts nothing around it, though the engine lets a component do that: in
 * 5.8 only a Canvas Panel can remove a widget that has something around it, every other panel leaves it on the screen.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Tooltip"))
class PRISMUI_API UPrismTooltipComponent : public UUIComponent
{
	GENERATED_BODY()

public:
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

	/** For tests and code that makes Widget Blueprints. */
	void SetSettings(const FPrismTooltipSettings& InSettings);
	const FPrismTooltipSettings& GetSettings() const { return Settings; }

	//~ UUIComponent
	virtual TSharedRef<SWidget> RebuildWidgetWithContent(TSharedRef<SWidget> Content) override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValidForOwner(const UWidget* OwnerWidget, FDataValidationContext& Context) const override;
#endif

protected:
	//~ UUIComponent
	virtual void OnConstruct() override;
	virtual void OnDestruct() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tooltip", meta = (ShowOnlyInnerProperties))
	FPrismTooltipSettings Settings;

private:
	void HandleMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event);
	void HandleMouseLeave(const FPointerEvent& Event);
	void HandleFocusChanging(const FFocusEvent& Event, const FWeakWidgetPath& OldPath, const TSharedPtr<SWidget>& OldWidget, const FWidgetPath& NewPath, const TSharedPtr<SWidget>& NewWidget);

	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UPrismTooltipPresenter> Presenter;

	/** The widget's Slate widget. */
	TWeakPtr<SWidget> Source;
	FDelegateHandle FocusHandle;
};
