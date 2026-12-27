#pragma once

#include "CoreMinimal.h"

class UBlueprint;
class UPrismTheme;

/**
 * The theme a Widget Blueprint is shown with in the designer, chosen on the designer's toolbar. Kept with the asset, so
 * everyone on the team sees it, and nowhere in the game: there the game's own theme counts.
 */
namespace PrismPreviewTheme
{
	void Startup();
	void Shutdown();

	/** Adds the choice to the toolbar of the Widget Blueprint editor. */
	void RegisterMenu();

	/** The theme chosen for a Widget Blueprint. Null: none, or its asset is gone. */
	UPrismTheme* Get(const UBlueprint& Blueprint);

	/** Null goes back to the project's default theme. */
	void Set(UBlueprint& Blueprint, const UPrismTheme* Theme);

	/** Shows every Widget Blueprint with one theme, whatever they have chosen, until this is called with null. Saved nowhere. */
	void SetForAll(const UPrismTheme* Theme);
	const UPrismTheme* GetForAll();
}
