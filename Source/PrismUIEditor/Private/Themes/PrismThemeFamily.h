#pragma once

#include "CoreMinimal.h"

class UPrismTheme;

/** Which themes belong together, for the columns of the Token Editor. */
namespace PrismThemeFamily
{
	/** The themes a theme takes its values from, the highest first. */
	TArray<UPrismTheme*> GetParents(const UPrismTheme& Theme);

	/** The theme's parents from the top, the theme, then the themes on top of it, each before its own children. */
	TArray<UPrismTheme*> GetFamily(UPrismTheme& Theme);

	/** The columns the person chose the last time, or the family. */
	TArray<UPrismTheme*> LoadColumns(UPrismTheme& Theme);
	void SaveColumns(const UPrismTheme& Theme, TConstArrayView<const UPrismTheme*> Columns);

	/** Every theme asset, sorted by name. */
	TArray<UPrismTheme*> GetAll();

	/** The name the theme gives itself, or the asset's name for a theme without one. */
	FText GetTitle(const UPrismTheme& Theme);

	/** An asset a token can be written to; not the theme Prism has in code. */
	bool IsAsset(const UPrismTheme& Theme);

	/** The themes a token used under Theme can go to: the theme and its parents, assets only. */
	TArray<UPrismTheme*> GetTargets(const UPrismTheme& Theme);
	/**
	 * The best of them: the highest, so that every theme of the game knows the token, but below the ones that come with the
	 * plugin, which an update replaces. Null when there is none.
	 */
	UPrismTheme* FindTarget(const UPrismTheme& Theme);

	/** Asks for a name and a place and makes a theme on top of another. Null when the person cancels. */
	UPrismTheme* CreateChild(UPrismTheme& Parent);
}
