#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PrismUISettings.generated.h"

class UInputAction;
class UInputMappingContext;
class UPrismKeyGlyphs;
class UPrismTheme;

/** Project-wide Prism UI settings (Project Settings > Plugins > Prism UI). */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Prism UI"))
class PRISMUI_API UPrismUISettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPrismUISettings();

	virtual FName GetCategoryName() const override { return FName(TEXT("Plugins")); }

	/** Theme used at start-up and in the designer. Empty uses the built-in dark theme. */
	UPROPERTY(Config, EditAnywhere, Category = "Theme")
	TSoftObjectPtr<UPrismTheme> DefaultTheme;

	/** Themes the game offers (for a settings screen, for example). Purely informational to the plugin. */
	UPROPERTY(Config, EditAnywhere, Category = "Theme")
	TArray<TSoftObjectPtr<UPrismTheme>> AvailableThemes;

	/**
	 * The frame size the UI is designed at in Figma. The DPI curve of the project should give a scale of 1.0 at this
	 * size; the Prism debug overlay reports the difference.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Design", meta = (ClampMin = "1"))
	FIntPoint DesignResolution = FIntPoint(1920, 1080);

	/** Default for new shapes: round positions to whole device pixels so thin strokes stay crisp. */
	UPROPERTY(Config, EditAnywhere, Category = "Design")
	bool bPixelSnappingByDefault = true;

	/**
	 * How finely Prism Text draws the textures of its soft shadows (blur, spread, inner and long shadows), as a share
	 * of the screen's pixels: 1 is full resolution, 0.5 half (about a quarter of the memory and drawing time), 0.05 a
	 * twentieth. Only those textures change: the letters, and the lines they sit on, stay as they are. A shadow is
	 * never drawn coarser than its blur hides (1.5 pixels of its deviation), so hard and slightly blurred shadows stay
	 * sharp and only wide blurs go as low as the setting. The console variable Prism.TextShadow.Resolution overrides it
	 * at run time, for a graphics quality option.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Performance", meta = (ClampMin = "0.05", ClampMax = "1", UIMin = "0.05", UIMax = "1"))
	float TextShadowResolution = 0.5f;

	/**
	 * The viewport layer of a Prism Dialog opened without a stack: above the game's screens and below Prism tooltips
	 * (10000 by default), so a tooltip inside a dialog still shows. Each dialog open at the same time goes one above
	 * the last.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Dialog")
	int32 DialogZOrder = 1000;

	/**
	 * The viewport layer of an open Prism Menu: above dialogs and notifications, and below Prism tooltips (10000 by
	 * default), which say why one of its rows cannot be chosen. Each submenu goes one above its menu.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	int32 MenuZOrder = 9000;

	/**
	 * The Input Action that opens the menu of the focused widget (Prism Menu component). Its keys come from the player's
	 * mapping contexts, such as the UI Mapping Context. Empty: the gamepad's top face button opens it. The keyboard's Menu
	 * key and Shift+F10 always do.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Menu")
	TSoftObjectPtr<UInputAction> MenuAction;

	/**
	 * The Input Action that picks up the focused item of a Prism Tile View with Allow Drag Drop on, to carry it with keys or
	 * a gamepad. Its keys come from the player's mapping contexts, such as the UI Mapping Context. Empty: M and the
	 * gamepad's left face button do.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Drag and Drop")
	TSoftObjectPtr<UInputAction> MoveAction;

	/**
	 * The viewport layer of notifications when no Prism Toast Host is on screen: above dialogs and below Prism tooltips
	 * by default. A host placed in a widget is drawn where that widget is.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Notifications")
	int32 NotificationZOrder = 5000;

	/**
	 * Input mappings the UI needs everywhere (accept, back), added for every local player as soon as it has a player
	 * controller and kept for as long as it exists. CommonUI and the Prism Key Hint find an Input Action's keys only
	 * in mapping contexts the player has. Empty adds nothing. A game that clears all mappings itself adds it again.
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Input")
	TSoftObjectPtr<UInputMappingContext> UIMappingContext;

	/** The priority of the UI mappings among the player's mapping contexts: higher wins a key that two contexts map. */
	UPROPERTY(Config, EditAnywhere, Category = "Input")
	int32 UIMappingContextPriority = 0;

	/** What keys are called on Prism Key Hints and action bars. Empty uses the built-in names (Prism Key Glyphs). */
	UPROPERTY(Config, EditAnywhere, Category = "Input")
	TSoftObjectPtr<UPrismKeyGlyphs> KeyGlyphs;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
};
