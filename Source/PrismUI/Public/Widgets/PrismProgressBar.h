#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismProgressBarStyle.h"
#include "PrismProgressBar.generated.h"

class SPrismProgressBar;
class UPrismTheme;

/**
 * A progress bar with an independent track, fill and buffer.
 *
 * Horizontal or vertical, from either end, plain or segmented, with a value that animates and an indeterminate mode
 * for work of unknown length. Thickness is a number of its own, not something derived from an image. As a Ring the same
 * bar is bent into a circle: hold progress, cooldowns, downloads. A ring draws colours and gradients only.
 */
UCLASS(meta = (DisplayName = "Prism Progress Bar"))
class PRISMUI_API UPrismProgressBar : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismProgressBar(const FObjectInitializer& ObjectInitializer);

	/** Sets the value, 0 to 1. The fill moves there with the style's value transition unless bAnimate is false. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetPercent(float InPercent, bool bAnimate = true);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Progress Bar")
	float GetPercent() const { return Percent; }

	/** Sets the buffer value, 0 to 1. It is drawn only where it is ahead of the value. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetBufferPercent(float InPercent);

	/** Shows a piece moving back and forth instead of a value, for work whose length is not known. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetIsIndeterminate(bool bInIndeterminate);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetShape(EPrismProgressShape InShape);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetDirection(EPrismProgressDirection InDirection);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetSegments(int32 InSegments);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetStyle(UPrismProgressBarStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Progress Bar")
	void SetLook(const FPrismProgressBarLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismProgressBarLook& GetEffectiveLook() const;
	TSharedPtr<SPrismProgressBar> GetSlateProgressBar() const { return MyProgressBar; }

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

	/** Resolves shapes and measurements with the current theme and hands them to Slate. */
	void ApplyLook();

	/** The setter of the Percent property, which takes one value: Set Percent, with the style's transition. */
	void SetPercentAnimated(float InPercent);

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismProgressBarStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismProgressBarLook Look;

	/** The value, 0 to 1. A view model can bind to it; setting it this way animates as Set Percent does. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter, Setter = "SetPercentAnimated", BlueprintGetter = "GetPercent", Category = "Progress", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Percent = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float BufferPercent = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Progress")
	bool bIndeterminate = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	EPrismProgressShape Shape = EPrismProgressShape::Bar;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	EPrismProgressDirection Direction = EPrismProgressDirection::LeftToRight;

	/** Cuts the bar into this many equal pieces. 1 is a plain bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "1", UIMax = "20"))
	int32 Segments = 1;

	/** The length the bar asks for along its axis. A Fill slot stretches it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "0", EditCondition = "Shape == EPrismProgressShape::Bar", EditConditionHides))
	float Length = 200.f;

	/** The size the ring asks for. A Fill slot stretches it, as far as it stays round. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "0", EditCondition = "Shape == EPrismProgressShape::Ring", EditConditionHides))
	float Diameter = 64.f;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismProgressBar> MyProgressBar;
	FPrismThemeBinding ThemeBinding;
};
