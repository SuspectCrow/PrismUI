#pragma once

#include "CoreMinimal.h"

class SWidget;

/**
 * Prism's button on the editor's status bars: the project's themes, each a click away from its Token Editor. While the
 * Token Editor previews a theme it is an amber warning that says so, since every Widget Blueprint is shown with that theme.
 */
namespace PrismThemeStatusBar
{
	/** Adds it to the status bars of the level editor and of Prism's own windows, and as the warning alone to those of the Blueprint editors. */
	void RegisterMenu();

	/** bWarningOnly: there only while a theme is previewed. */
	TSharedRef<SWidget> MakeButton(bool bWarningOnly);

	/** Previewed theme's name in a warning, else the button's usual name. */
	FText GetLabel();
}
