#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismLayeredBarStyle.h"
#include "PrismLayeredBar.generated.h"

class SPrismLayeredBar;
class UPrismTheme;

/**
 * One bar that shows a value with the things that change it: health with the part poison will take, a maximum
 * lowered by hunger, the damage just taken fading out behind the fill.
 *
 * The layers and their looks come from the style (or the widget's own Look); the game only sets numbers by layer
 * name, in its own units against Max. The bar knows nothing of health or poison. Nothing ticks at rest.
 */
UCLASS(meta = (DisplayName = "Prism Layered Bar"))
class PRISMUI_API UPrismLayeredBar : public UWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismLayeredBar(const FObjectInitializer& ObjectInitializer);

	/**
	 * Sets a layer's value in game units (0 to Max): a Fill's value, an Attached or Cap layer's length. The layer moves
	 * there with its transition unless bAnimate is false. Trail layers take no value: they follow their target.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetLayerValue(FName Layer, float Value, bool bAnimate = true);

	/** The value last set for a layer, in game units. 0 for a layer never set. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Layered Bar")
	float GetLayerValue(FName Layer) const;

	/** Places a named marker at a value in game units (0 to Max). 0 or less hides it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetMarkerValue(FName Marker, float Value);

	/** The value last set for a marker, in game units. 0 for a marker never set. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Layered Bar")
	float GetMarkerValue(FName Marker) const;

	/** The value a full bar stands for. Every layer value is measured against it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetMax(float InMax);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Layered Bar")
	float GetMax() const { return Max; }

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetDirection(EPrismProgressDirection InDirection);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetSegments(int32 InSegments);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetStyle(UPrismLayeredBarStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Layered Bar")
	void SetLook(const FPrismLayeredBarLook& InLook);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	const FPrismLayeredBarLook& GetEffectiveLook() const;
	TSharedPtr<SPrismLayeredBar> GetSlateLayeredBar() const { return MyLayeredBar; }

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

	/** Resolves the track, the layers and the measurements with the current theme and hands them to Slate. */
	void ApplyLook();

	/** Hands every layer's value to Slate. */
	void ApplyValues(bool bAnimate);

	/** Index of the first layer with this name in the effective look, or INDEX_NONE. */
	int32 FindLayerIndex(FName Layer) const;
	int32 FindMarkerIndex(FName Marker) const;

	/** A value in game units as a share of the bar. */
	float ToShare(float Value) const { return Max > 0.f ? Value / Max : 0.f; }

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismLayeredBarStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismLayeredBarLook Look;

	/** The value a full bar stands for. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Values", meta = (ClampMin = "0"))
	float Max = 100.f;

	/** Layer values by layer name, in game units. Set here to preview the bar in the designer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Values")
	TMap<FName, float> Values;

	/** Marker values by marker name, in game units. Set here to preview the markers in the designer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Values")
	TMap<FName, float> MarkerValues;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	EPrismProgressDirection Direction = EPrismProgressDirection::LeftToRight;

	/** Cuts the bar into this many equal pieces. 1 is a plain bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "1", UIMax = "20"))
	int32 Segments = 1;

	/** The length the bar asks for along its axis. A Fill slot stretches it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "0"))
	float Length = 200.f;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismLayeredBar> MyLayeredBar;
	FPrismThemeBinding ThemeBinding;
};
