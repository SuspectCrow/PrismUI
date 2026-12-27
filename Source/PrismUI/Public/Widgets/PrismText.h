#pragma once

#include "CoreMinimal.h"
#include "Components/TextBlock.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismTextStyle.h"
#include "PrismText.generated.h"

class SBox;
class SPrismTextBlock;
class UMaterialInstanceDynamic;
class SPrismTextShadow;
class UPrismTheme;
struct FPrismResolvedTypography;

/**
 * Text that takes its font, size, line height, letter spacing and colour from a text style of the theme
 * (Heading.Large, Body.Medium...). Change the theme's font and every Prism Text follows.
 *
 * Its colour can be a gradient over the whole text (Color Mode Gradient). Effects add shadows (several: drop, inner or
 * long, each with its blur and colour) and a material the letters are drawn with (an image, or a material of your own).
 * A Text Style asset holds all of it for many texts at once.
 *
 * It is the engine's Text widget underneath, so localisation, shaping, right-to-left text, font fallback, wrapping and
 * clipping behave exactly as they do there. Clear the Typography token and it is a plain Text widget again.
 */
UCLASS(meta = (DisplayName = "Prism Text"))
class PRISMUI_API UPrismText : public UTextBlock, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismText(const FObjectInitializer& ObjectInitializer);

	/** Switches the text style (a Typography token of the theme). A Text Style asset, when set, takes precedence. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetTypography(FName InTypography);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Text")
	FName GetTypography() const { return Typography; }

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetColorMode(EPrismTextColorMode InColorMode);

	/** Sets a colour of its own for this text (and switches the colour mode to Custom). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetTextColor(const FPrismColor& InColor);

	/** Sets a colour of the theme by its name (Text.Secondary, Danger...). The text follows the theme when it changes. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text", meta = (AdvancedDisplay = "Opacity"))
	void SetTextColorToken(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetColorTokenOptions")) FName Token, float Opacity = 1.f);

	/** Sets a fixed colour, the same in every theme. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetTextColorValue(FLinearColor Color);

	/** Sets a gradient of its own for this text (and switches the colour mode to Gradient). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetTextGradient(const FPrismGradient& InGradient);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Text")
	FPrismGradient GetTextGradient() const { return TextGradient; }

	/** Uses a shared design (text style, colour, effects) instead of this text's own. Null goes back to its own. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetStyle(UPrismTextStyle* InStyle);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Text")
	UPrismTextStyle* GetStyle() const { return Style; }

	/**
	 * Sets this text's own shadows and material (used when no Style is set). Shadows show on a text whose shadow
	 * list had at least one entry when it was built; give it a hidden one to add shadows at run time.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetEffects(const FPrismTextEffects& InEffects);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Text")
	FPrismTextEffects GetEffects() const { return Effects; }

	/**
	 * Where the text sits when its slot gives it more height than it needs. Changing it on a widget that is already
	 * on screen works when it was built with an alignment other than Fill; otherwise it applies the next time the
	 * widget is built.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	void SetTextVerticalAlignment(EVerticalAlignment InAlignment);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/**
	 * True when a text style of the theme sets this text's font, line height and transform policy: its Typography token
	 * (the Style's, when one is set) resolves in the theme this widget uses. The engine's own settings for these are not
	 * used then.
	 */
	bool IsTypographyActive() const;

	/**
	 * True when Prism sets the text colour: Custom, Inherit or a gradient that can be drawn, or Theme while a typography
	 * is active. The engine's Color and Opacity is not used then.
	 */
	bool IsColorSetByPrism() const;

	/** The Slate widget that draws the shadows, while the text has a shadow layer. For tests and tools. */
	TSharedPtr<SPrismTextShadow> GetShadowWidget() const { return MyShadowBlock; }

	/** The material the letters are drawn with in the Gradient colour mode, while there. For tests and tools. */
	UMaterialInstanceDynamic* GetGradientMaterial() const { return GradientMaterial; }

	/** The text block above the text that draws its inner shadows, while the text has a shadow layer. For tests and tools. */
	TSharedPtr<STextBlock> GetInnerShadowWidget() const { return MyInnerShadowBlock; }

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
	virtual void OnBindingChanged(const FName& Property) override;

	//~ UTextBlock: each of these reaches the text block; the shadow layer must follow.
	virtual void OnTextChanged() override;
	virtual void OnFontChanged() override;
	virtual void OnShapedTextOptionsChanged(FShapedTextOptions InShapedTextOptions) override;
	virtual void OnJustificationChanged(ETextJustify::Type InJustification) override;
	virtual void OnWrappingPolicyChanged(ETextWrappingPolicy InWrappingPolicy) override;
	virtual void OnAutoWrapTextChanged(bool InAutoWrapText) override;
	virtual void OnWrapTextAtChanged(float InWrapTextAt) override;
	virtual void OnLineHeightPercentageChanged(float InLineHeightPercentage) override;
	virtual void OnApplyLineHeightToBottomLineChanged(bool InApplyLineHeightToBottomLine) override;
	virtual void OnMarginChanged(const FMargin& InMargin) override;

	/** Resolves the text style, colour and effects with the current theme and applies what changed. */
	void ApplyTypography();

	/**
	 * In the Gradient colour mode with stops: the gradient material, made once, given the resolved gradient, and told to
	 * the text block. Otherwise null, and the text block is told there is none.
	 */
	UMaterialInstanceDynamic* UpdateGradientMaterial(const UPrismTheme* Theme);

	/** Copies the text, font and layout settings to the shadow layers, so the shadows sit exactly on the letters. */
	void SyncShadowLayer();

	/** Puts the widget's Margin on every Slate layer, moved down by LineOffset. */
	void SyncMargin();

	/** Copies the text to the shadow layers: the masks see a new text for themselves, so nothing else is redone. */
	void SyncShadowText();

	/** Copies the font to the shadow layers, the inner layer's with its material, and shows that layer only when used. */
	void SyncShadowFonts();

	/** SyncShadowLayer, for a layout setting the masks cannot see (justification, wrapping): they are made again. */
	void SyncShadowLayout();

	/** The Typography token in effect, resolved in Theme. False when it is None or the theme has no such text style. */
	bool ResolveActiveTypography(const UPrismTheme& Theme, FPrismResolvedTypography& OutResolved) const;

	/** In the Gradient colour mode: the gradient has stops in this theme and its material loads. */
	bool CanDrawGradient(const UPrismTheme& Theme) const;

	/** The colour mode really used: Gradient falls back to Theme when its gradient cannot be drawn. */
	static EPrismTextColorMode GetActiveColorMode(EPrismTextColorMode Mode, bool bGradientDrawn);

	/** Whether ApplyTypography sets the colour for this active mode. IsColorSetByPrism and ApplyTypography both ask it. */
	static bool DoesColorModeSetColor(EPrismTextColorMode ActiveMode, bool bTypographyActive) { return ActiveMode != EPrismTextColorMode::Theme || bTypographyActive; }

	FName GetEffectiveTypography() const { return Style ? Style->Typography : Typography; }
	EPrismTextColorMode GetEffectiveColorMode() const { return Style ? Style->ColorMode : ColorMode; }
	const FPrismColor& GetEffectiveTextColor() const { return Style ? Style->TextColor : TextColor; }
	const FPrismGradient& GetEffectiveTextGradient() const { return Style ? Style->TextGradient : TextGradient; }
	const FPrismTextEffects& GetEffectiveEffects() const { return Style ? Style->Effects : Effects; }

	/** The shadow layer reads these every frame, because the engine's setters for them tell no one. */
	bool GetShadowAutoWrapText() const { return GetAutoWrapText(); }
	ETextTransformPolicy GetShadowTransformPolicy() const { return GetTextTransformPolicy(); }
	/** The engine's own shadow offset moves the letters (away from a negative offset), so the shadow layer takes it too. */
	FVector2D GetShadowLayerEngineOffset() const { return GetShadowOffset(); }

	/** A shared design: text style, colour and effects. When set, it is used instead of the settings below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismTextStyle> Style;

	/** Text style of the theme. None leaves the font settings of the widget as they are. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Body.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr"))
	EPrismTextColorMode ColorMode = EPrismTextColorMode::Theme;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr && ColorMode == EPrismTextColorMode::Custom", EditConditionHides))
	FPrismColor TextColor = FPrismColor(FName(TEXT("Text.Primary")));

	/**
	 * The gradient the letters are drawn with, over the whole text box: across every line, and by where a letter is,
	 * not its place in the line. Its stops can be theme tokens. It replaces the Material of the effects; with no stops
	 * the text takes its theme colour.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr && ColorMode == EPrismTextColorMode::Gradient", EditConditionHides))
	FPrismGradient TextGradient;

	/** Shadows under the text and the material its letters are drawn with. Used when no Style is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr"))
	FPrismTextEffects Effects;

	/**
	 * Where the text sits when its slot gives it more height than it needs (a Fill slot, a fixed-height row).
	 * Fill is the engine's behaviour (text at the top) and costs nothing; any other value wraps the text in a box.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TEnumAsByte<EVerticalAlignment> TextVerticalAlignment = VAlign_Fill;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", AdvancedDisplay)
	TObjectPtr<UPrismTheme> ThemeOverride;

	/** The text block, Prism's own: it tells the gradient material where the text's box is. */
	TSharedPtr<SPrismTextBlock> MyPrismTextBlock;

	/** Only there when the text is aligned: plain text has no wrapper. */
	TSharedPtr<SBox> MyAlignmentBox;

	/** Only there when the text has shadow entries (or in the designer): under the text block, the same text. */
	TSharedPtr<SPrismTextShadow> MyShadowBlock;

	/** There with the shadow block, above the text block: draws the inner shadows. Collapsed while there are none. */
	TSharedPtr<STextBlock> MyInnerShadowBlock;

	/** How far down the letters move to be in the middle of the text's box. 0 without a text style. */
	float LineOffset = 0.f;

	/** The Gradient colour mode's material: made the first time it is needed and kept, as each text has its own box. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GradientMaterial;

	/** The effect material this text put in its font, so it can take it out again when the effect changes. */
	TWeakObjectPtr<UObject> AppliedFontMaterial;

	/** Shadows asked for on a text built without a shadow layer are reported once, not on every change. */
	bool bReportedMissingShadowLayer = false;

	FPrismThemeBinding ThemeBinding;
};
