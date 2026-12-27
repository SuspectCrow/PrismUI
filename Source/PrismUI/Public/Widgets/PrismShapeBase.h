#pragma once

#include "CoreMinimal.h"
#include "Components/ContentWidget.h"
#include "Core/PrismSideTokens.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "PrismShapeBase.generated.h"

class SPrismShape;
class UPrismTheme;

/**
 * What every shape widget shares: one optional child, padding and alignment for it, size limits, a theme override
 * and the Slate widget's lifetime. Subclasses decide what is drawn (ApplyAppearance).
 */
UCLASS(Abstract)
class PRISMUI_API UPrismShapeBase : public UContentWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismShapeBase(const FObjectInitializer& ObjectInitializer);

	/** Space between the shape's edge and its child, on every side: the sides' tokens are let go. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetContentPadding(FMargin InPadding);
	void SetContentPadding(const FMargin& InPadding, const FPrismSideTokens& InTokens);

	/** A theme number for each side of the content padding. A side with None keeps its number. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetContentPaddingTokens(const FPrismSideTokens& InTokens);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetContentAlignment(EHorizontalAlignment InHorizontalAlignment, EVerticalAlignment InVerticalAlignment);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Shape")
	void SetSizeConstraints(const FPrismSizeConstraints& InSize);

	/** Sets a theme for this widget and everything inside it. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismSizeConstraints& GetSizeConstraints() const { return Size; }

	/** The Slate widget, while there is one. For tests and for C++ widgets that build on a shape. */
	TSharedPtr<SPrismShape> GetSlateShape() const { return MyShape; }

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

	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

	/**
	 * Resolves the widget's look with the current theme and hands it to MyShape (which is valid when this is called).
	 * bAnimate is true when the change comes from interaction and may play a transition, false when the widget is
	 * being built or its properties were edited.
	 */
	virtual void ApplyAppearance(bool bAnimate) PURE_VIRTUAL(UPrismShapeBase::ApplyAppearance, );

	/** Hands the content padding, its tokens resolved, to MyShape. */
	void ApplyContentPadding();

	/** Calls ApplyAppearance when there is a Slate widget to apply it to. */
	void RefreshAppearance(bool bAnimate);

	/** Space between the shape's edge and its child. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Content")
	FMargin ContentPadding;

	/** A theme number token for each side of Content Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Content")
	FPrismSideTokens ContentPaddingTokens;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Content")
	TEnumAsByte<EHorizontalAlignment> ContentHorizontalAlignment = HAlign_Fill;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Content")
	TEnumAsByte<EVerticalAlignment> ContentVerticalAlignment = VAlign_Fill;

	/** Size limits, so no Size Box is needed around this widget. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Size")
	FPrismSizeConstraints Size;

	/** A theme for this widget and everything inside it. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	/** Rounds the position to whole pixels so thin strokes stay crisp. Turn off for shapes that move smoothly. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", AdvancedDisplay)
	bool bPixelSnapping = true;

	TSharedPtr<SPrismShape> MyShape;
	FPrismThemeBinding ThemeBinding;
};
