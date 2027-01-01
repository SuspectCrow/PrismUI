#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Styles/PrismLook.h"
#include "PrismThemeLibrary.generated.h"

class ULocalPlayer;
class UPrismTheme;
class UWidget;

/** Blueprint access to themes and tokens, plus the token lists the details panel shows in its dropdowns. */
UCLASS()
class PRISMUI_API UPrismThemeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The theme a widget uses: an override on it or an ancestor, its player's theme, the game's theme. Never null. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme", meta = (DefaultToSelf = "Widget"))
	static UPrismTheme* GetWidgetTheme(const UWidget* Widget);

	/** Switches the theme of the whole game. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme", meta = (WorldContext = "WorldContextObject"))
	static void SetActiveTheme(const UObject* WorldContextObject, UPrismTheme* Theme);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme", meta = (WorldContext = "WorldContextObject"))
	static UPrismTheme* GetActiveTheme(const UObject* WorldContextObject);

	/** Gives one local player their own theme (split-screen). A null theme removes it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	static void SetPlayerTheme(ULocalPlayer* Player, UPrismTheme* Theme);

	/** The built-in dark theme, or its light variant. Useful for a quick light/dark switch before theme assets exist. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	static UPrismTheme* GetBuiltInTheme(bool bLight = false);

	/** Resolves a colour (token or fixed value) with the widget's theme. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme", meta = (DefaultToSelf = "Widget"))
	static FLinearColor ResolveColor(const UWidget* Widget, const FPrismColor& Color);

	/** A colour token of the widget's theme. Returns Fallback when the theme does not define it. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme", meta = (DefaultToSelf = "Widget", AdvancedDisplay = "Fallback"))
	static FLinearColor GetThemeColor(const UWidget* Widget, FName Token, FLinearColor Fallback = FLinearColor::White);

	/** A number token (spacing, radius, duration...) of the widget's theme. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme", meta = (DefaultToSelf = "Widget", AdvancedDisplay = "Fallback"))
	static float GetThemeNumber(const UWidget* Widget, FName Token, float Fallback = 0.f);

	/**
	 * Plays a sound of the widget's theme (Sound.Error, Sound.Notify, Sound.Back...), also while the game is paused.
	 * Prism widgets play their own; this is for what only the game knows: a purchase refused, a message, a screen closed.
	 * Silent when the theme does not have the sound.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Sound", meta = (DefaultToSelf = "Widget"))
	static void PlayThemeSound(const UWidget* Widget, UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions")) FName Token);

	/**
	 * Reduced motion, for an accessibility setting: every Prism widget changes at once, spinners turn slowly and skeletons
	 * stand still. One switch for the whole game; it is the console variable Prism.ReducedMotion, which is not saved.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Motion")
	static void SetReducedMotion(bool bReduced);

	/** Whether the player wants reduced motion: ask before playing an animation of your own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Motion")
	static bool IsMotionReduced();

	/**
	 * The size of every text that has a text style of the theme, for an accessibility setting: 1 is the theme's own, 1.5
	 * half as large again (0.5 to 2). One value for the whole game; it is the console variable Prism.TextScale, which is
	 * not saved.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Text")
	static void SetTextScale(float Scale = 1.f);

	/** The text size the player wants, for a layout of your own that has to make room for it. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Text")
	static float GetTextScale();

	/**
	 * Converts a hex colour as shown in Figma (#RRGGBB or #RRGGBBAA) to a linear colour.
	 * Figma hex values are sRGB; typing the same numbers into a linear colour's RGB fields gives a different colour.
	 */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Color")
	static FLinearColor ColorFromHex(const FString& Hex);

	/** The sRGB hex form (#RRGGBBAA) of a linear colour, for comparing against Figma. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Color")
	static FString ColorToHex(FLinearColor Color);

	/** The look a button Variant has from code: a start for a button style of your own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Theme")
	static FPrismInteractiveLook GetBuiltInButtonLook(EPrismButtonVariant Variant);

	/** Token lists for the details panel dropdowns. They come from the project's default theme and the built-in one. */
	UFUNCTION()
	static TArray<FName> GetColorTokenOptions();

	UFUNCTION()
	static TArray<FName> GetNumberTokenOptions();

	UFUNCTION()
	static TArray<FName> GetFontTokenOptions();

	UFUNCTION()
	static TArray<FName> GetTypographyTokenOptions();

	UFUNCTION()
	static TArray<FName> GetShadowTokenOptions();

	UFUNCTION()
	static TArray<FName> GetGradientTokenOptions();

	UFUNCTION()
	static TArray<FName> GetEasingTokenOptions();

	UFUNCTION()
	static TArray<FName> GetIconTokenOptions();

	UFUNCTION()
	static TArray<FName> GetSoundTokenOptions();

	/** Names of the theme's styles, one list for each kind of widget: only the styles it can use. */
	UFUNCTION()
	static TArray<FName> GetButtonStyleOptions();

	UFUNCTION()
	static TArray<FName> GetToggleStyleOptions();

	UFUNCTION()
	static TArray<FName> GetTooltipStyleOptions();

	UFUNCTION()
	static TArray<FName> GetSelectStyleOptions();

	UFUNCTION()
	static TArray<FName> GetSectionStyleOptions();

	UFUNCTION()
	static TArray<FName> GetDialogStyleOptions();

	UFUNCTION()
	static TArray<FName> GetMenuStyleOptions();

	UFUNCTION()
	static TArray<FName> GetCarouselStyleOptions();

	UFUNCTION()
	static TArray<FName> GetNumberBoxStyleOptions();

	UFUNCTION()
	static TArray<FName> GetDragStyleOptions();
};
