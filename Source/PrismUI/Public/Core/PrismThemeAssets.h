#pragma once

#include "CoreMinimal.h"

class UPrismTheme;

/**
 * Loads what a theme references softly (its fonts, icons and sounds) and keeps it in memory while the theme is in use.
 *
 * Themes point at fonts, icons and sounds by soft reference so that a project with many themes does not load every
 * asset of every theme. The cost is that an asset may not be in memory when a widget first asks for it; this class
 * closes that gap.
 */
class PRISMUI_API FPrismThemeAssets
{
public:
	/**
	 * Makes sure the theme's assets are loaded or on their way. When a load finishes, themed widgets are told to
	 * resolve again. With bAllowSyncLoad the assets are loaded before the call returns (the designer needs that).
	 * An asset that is not there is asked for once until the program restarts, with a warning.
	 */
	static void Ensure(const UPrismTheme* Theme, bool bAllowSyncLoad);

	/** Releases every asset kept for themes. Called when the module shuts down. */
	static void ReleaseAll();
};
