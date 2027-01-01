#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Engine/DataAsset.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateTypes.h"
#include "PrismTheme.generated.h"

class UFont;
class UPrismGradientPreset;
class UPrismKeyGlyphs;
class UPrismStyleAsset;
class USoundBase;

/** A font family of the theme (Primary, Display, Monospace...). */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismFontFamily
{
	GENERATED_BODY()

	/** The font asset. Loaded when a theme that uses it becomes active, not when the theme asset is loaded. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Font")
	TSoftObjectPtr<UFont> Font;

	/** Typeface used when a text style names one the font does not have. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Font")
	FName DefaultTypeface = TEXT("Regular");
};

/**
 * A text style: Heading.Large, Body.Medium, Label.Small...
 * Sizes are in pixels at 100% scale, the unit Figma shows, whatever the project's font DPI setting is.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTypography
{
	GENERATED_BODY()

	/** Font family token of the theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetFontTokenOptions"))
	FName FontFamily = TEXT("Primary");

	/** Typeface inside the font asset: Regular, Medium, Bold... This is how font weight is chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	FName Typeface = TEXT("Regular");

	/** Font size in pixels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography", meta = (ClampMin = "1", UIMax = "128"))
	float Size = 16.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	EPrismLineHeightUnit LineHeightUnit = EPrismLineHeightUnit::Auto;

	/** Line height in pixels or percent of the font size, depending on the unit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography", meta = (EditCondition = "LineHeightUnit != EPrismLineHeightUnit::Auto", ClampMin = "0"))
	float LineHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	EPrismLetterSpacingUnit LetterSpacingUnit = EPrismLetterSpacingUnit::Percent;

	/** Extra space between letters, in pixels or percent of the font size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	float LetterSpacing = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography", meta = (InlineEditConditionToggle))
	bool bHasColor = false;

	/** Text colour of the style. Without it the text widget's own colour is used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography", meta = (EditCondition = "bHasColor"))
	FPrismColor Color = FPrismColor(FName(TEXT("Text.Primary")));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	ETextTransformPolicy Transform = ETextTransformPolicy::None;
};

/** A named list of shadows, used as one unit (Shadow.Sm, Shadow.Md...). */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismShadowPreset
{
	GENERATED_BODY()

	/** The first shadow is on top. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shadow")
	TArray<FPrismShadow> Layers;
};

/** A text style resolved to what Slate needs. */
struct PRISMUI_API FPrismResolvedTypography
{
	FSlateFontInfo Font;
	/** Multiplier on the font's own line height that gives the style's line height. */
	float LineHeightPercentage = 1.f;
	/**
	 * How far down a line has to move to sit in the middle of its line height, as in Figma and CSS: half of the room the
	 * line height adds. Slate leaves all of it below the line. Below 0 when the line height is less than the font's own.
	 */
	float HalfLeading = 0.f;
	bool bHasColor = false;
	FLinearColor Color = FLinearColor::White;
	ETextTransformPolicy Transform = ETextTransformPolicy::None;
};

/**
 * A theme: every design value of the UI in one asset.
 *
 * Widgets and style assets refer to values by token name, so switching the theme (or editing it) changes everything
 * that uses the token. It can name whole widget styles as well, and so change shapes with its colours. A theme can have
 * a parent: values it does not define come from the parent. A dark theme is then just a light theme's child that
 * overrides the colours.
 */
UCLASS(BlueprintType)
class PRISMUI_API UPrismTheme : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Name shown to players and in tools. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	FText DisplayName;

	/** Values this theme does not define are looked up here. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> Parent;

	/** Semantic colours: Primary, Surface, Text.Primary, Border, Error... Alpha is part of the colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors")
	TMap<FName, FLinearColor> Colors;

	/**
	 * Colours that take another token's value: Primary = Blue.500, Button.Background = Primary. The other can be an alias
	 * too. It is looked up from the active theme down, so a child theme that changes Blue.500 changes everything that leads
	 * to it. A name that is also in Colors of the same theme keeps the value there.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Colors", meta = (GetValueOptions = "GetColorAliasOptions"))
	TMap<FName, FName> ColorAliases;

	/** Font families: Primary, Secondary, Display, Monospace, Fallback. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	TMap<FName, FPrismFontFamily> Fonts;

	/** Text styles: Heading.Large, Body.Medium, Label.Small... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Typography")
	TMap<FName, FPrismTypography> Typography;

	/**
	 * Every numeric token, grouped by name prefix: Spacing.*, Radius.*, Border.*, Opacity.*, Icon.*, Blur.* and
	 * Duration.* (seconds).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers")
	TMap<FName, float> Numbers;

	/** Numbers that take another token's value: Radius.Button = Radius.Md. They work as Color Aliases do. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Numbers", meta = (GetValueOptions = "GetNumberAliasOptions"))
	TMap<FName, FName> NumberAliases;

	/** Shadow presets: Shadow.Sm, Shadow.Md, Shadow.Lg... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shadows")
	TMap<FName, FPrismShadowPreset> Shadows;

	/**
	 * Gradients by name (Gradient.Hero...), a Prism Gradient Preset each, for the Gradient Token of a fill or a text
	 * gradient. Another theme can give the same name other colours. Loaded when a theme that uses them becomes active, as
	 * fonts are.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gradients")
	TMap<FName, TSoftObjectPtr<UPrismGradientPreset>> Gradients;

	/** Easing curves: Easing.Standard, Easing.Emphasized... */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Easings")
	TMap<FName, FPrismEasingCurve> Easings;

	/**
	 * Icons by name (Coin, Warning...), a texture or a User Interface material each, for Prism Icon, Prism Button's
	 * icons and Prism Rich Text's <icon id="Coin"/>. Loaded when a theme that uses them becomes active, as fonts are.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icons", meta = (AllowedClasses = "/Script/Engine.Texture,/Script/Engine.MaterialInterface"))
	TMap<FName, TSoftObjectPtr<UObject>> Icons;

	/**
	 * What keys are called and their icons while this theme is active, for Prism Key Hint, Key Selector and Action Bar.
	 * Empty: the parent theme's, then the one in Project Settings > Prism UI. The asset is used whole: a key it does not
	 * list gets the engine's short name.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TSoftObjectPtr<UPrismKeyGlyphs> KeyGlyphs;

	/**
	 * UI sounds: Sound.Hover, Sound.Click, Sound.Back, Sound.Toggle, Sound.Tick, Sound.Error, Sound.Open, Sound.Close,
	 * Sound.Notify, and any of your own for Play Theme Sound. One that is missing or empty makes no sound. Loaded when a
	 * theme that uses them becomes active, as fonts are.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	TMap<FName, TSoftObjectPtr<USoundBase>> Sounds;

	/**
	 * Styles by name, any Prism style asset each. Some names are defaults, used by every widget that has no style of its
	 * own: CheckBox.Default, Switch.Default, RadioButton.Default, Select.Default, Section.Default, Dialog.Default,
	 * Menu.Default, Tooltip.Default, Carousel.Default, NumberBox.Default, Drag.Default, and for a Prism Button the one of
	 * its Variant: Button.Primary, Button.Secondary, Button.Outline, Button.Ghost, Button.Danger, Button.Tab. A default
	 * the theme does not have, or has without an asset, leaves the widget its built-in design. Any other name is used by
	 * the widgets that ask for it, with their Style Name or a button's Variant Name.
	 *
	 * Another theme can give the same name another asset, and so another shape. Loaded when a theme that uses them
	 * becomes active, as fonts are.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Styles")
	TMap<FName, TSoftObjectPtr<UPrismStyleAsset>> Styles;

	/** Looks a colour up in this theme and its parents, through aliases. Returns false, leaving OutColor untouched, when it is not defined. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	bool FindColor(FName Token, FLinearColor& OutColor) const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	bool FindNumber(FName Token, float& OutValue) const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	FLinearColor GetColor(FName Token, FLinearColor Fallback = FLinearColor::White) const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	float GetNumber(FName Token, float Fallback = 0.f) const;

	const FPrismFontFamily* FindFont(FName Token) const;
	const FPrismTypography* FindTypography(FName Token) const;
	const FPrismShadowPreset* FindShadow(FName Token) const;
	const TSoftObjectPtr<UPrismGradientPreset>* FindGradient(FName Token) const;
	const FPrismEasingCurve* FindEasing(FName Token) const;
	const TSoftObjectPtr<UObject>* FindIcon(FName Token) const;
	const TSoftObjectPtr<USoundBase>* FindSound(FName Token) const;
	const TSoftObjectPtr<UPrismStyleAsset>* FindStyle(FName Token) const;

	/**
	 * Turns a text style into a Slate font and line height. Returns false when the style is not defined.
	 * A font that is not loaded yet resolves to the engine's default font; widgets resolve again once it has loaded.
	 */
	bool ResolveTypography(FName Token, FPrismResolvedTypography& OutResolved) const;

	/** Token names of one kind, from this theme and its parents, sorted. */
	void GetColorTokens(TArray<FName>& OutTokens) const;
	void GetNumberTokens(TArray<FName>& OutTokens) const;
	void GetFontTokens(TArray<FName>& OutTokens) const;
	void GetTypographyTokens(TArray<FName>& OutTokens) const;
	void GetShadowTokens(TArray<FName>& OutTokens) const;
	void GetGradientTokens(TArray<FName>& OutTokens) const;
	void GetEasingTokens(TArray<FName>& OutTokens) const;
	/** The Key Glyphs of this theme or the nearest parent that has some; empty when none does. */
	TSoftObjectPtr<UPrismKeyGlyphs> FindKeyGlyphs() const;

	void GetIconTokens(TArray<FName>& OutTokens) const;
	void GetSoundTokens(TArray<FName>& OutTokens) const;
	void GetStyleTokens(TArray<FName>& OutTokens) const;

	/** Soft-referenced assets (fonts, gradients, icons, sounds and styles) of this theme and its parents: all of them, or only those not in memory. */
	void GatherSoftAssets(TArray<FSoftObjectPath>& OutPaths, bool bOnlyUnloaded) const;

	/**
	 * The theme used when a project has not set one: a complete dark theme defined in code. It keeps every widget
	 * usable before any theme asset exists, and documents the token names the built-in widget styles expect.
	 */
	static UPrismTheme* GetBuiltInTheme();

	/** A light variant of the built-in theme: a child of it that overrides the colours. */
	static UPrismTheme* GetBuiltInLightTheme();

	/** Whether a font asset has a typeface (Regular, Bold...). A text style that names another uses its family's Default Typeface. */
	static bool FontHasTypeface(const UFont* Font, FName Typeface);

	/** Converts a pixel size (as in Figma) to the size FSlateFontInfo expects. */
	static float PixelsToFontSize(float Pixels);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif

private:
	/** What an alias can lead to, for its dropdown: the tokens of this theme and its parents, whichever theme is the default. */
	UFUNCTION()
	TArray<FName> GetColorAliasOptions() const;

	UFUNCTION()
	TArray<FName> GetNumberAliasOptions() const;

	/** Finds a token's value, following aliases. The nearest theme that has the token decides, by its value or its alias. */
	template <typename ValueType>
	bool FindValue(TMap<FName, ValueType> UPrismTheme::* Values, TMap<FName, FName> UPrismTheme::* Aliases, FName Token, ValueType& OutValue) const;

	/** Calls Visitor on this theme and then on each parent, until it returns true. Guards against parent loops. */
	template <typename VisitorType>
	bool VisitChain(VisitorType&& Visitor) const;

	template <typename MapType>
	void CollectTokens(MapType UPrismTheme::* Map, TArray<FName>& OutTokens) const;
};
