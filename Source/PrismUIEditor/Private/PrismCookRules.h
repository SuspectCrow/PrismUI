#pragma once

#include "CoreMinimal.h"

class UPrismUISettings;

/**
 * Assets Prism UI loads at run time by a path, which the cook does not follow on its own: the themes and the key glyphs
 * named in Project Settings and the assets its code names. Without this they would be missing from a packaged game, which
 * would fall back to the built-in theme and key names and draw soft text shadows hard.
 */
namespace PrismCookRules
{
	/** The packages of the settings' Default Theme, Available Themes and Key Glyphs, each once; empty entries and missing packages left out. */
	void GatherSettingsPackages(const UPrismUISettings& Settings, TArray<FName>& OutPackages);

	/**
	 * What the built-in theme refers to (its sounds and fonts), when it is the game's theme because Project Settings names
	 * none. A game with a Default Theme of its own does not carry them.
	 */
	void GatherBuiltInThemePackages(const UPrismUISettings& Settings, TArray<FName>& OutPackages);

	/** The packages Prism UI's code loads by a fixed path: the materials text shadows are drawn with. */
	void GatherCodePackages(TArray<FName>& OutPackages);
}
