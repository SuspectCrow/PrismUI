#pragma once

#include "CoreMinimal.h"

class UPrismStyleAsset;
class UPrismTheme;
class UWidgetBlueprint;

/**
 * Finds wrong tokens: entries of a theme that lead nowhere or cannot be drawn, and names a style asset or a Widget
 * Blueprint uses that its theme does not have. UPrismTokenValidator reports them in the editor's Data Validation.
 */
namespace PrismTokenCheck
{
	struct FIssue
	{
		FText Message;
		/** Something is not drawn or played as asked. False: it falls back to something, which may not be what was meant. */
		bool bError = false;

		bool operator==(const FIssue& Other) const { return bError == Other.bError && Message.EqualTo(Other.Message); }
	};

	/** The themes a project's assets have to work with: its default theme and those it offers (Project Settings > Prism UI). */
	TArray<const UPrismTheme*> GetProjectThemes();

	/** A theme's parents, aliases, fonts, text styles, icons, sounds, gradients, styles and the tokens it uses itself. */
	void CheckTheme(const UPrismTheme& Theme, TArray<FIssue>& OutIssues);

	/**
	 * The token names an object uses, in its properties and the structs in them, that one of the themes does not have. A
	 * token is any FName whose dropdown is one of the token lists of UPrismThemeLibrary. Left out: values the object has
	 * from its class, properties its other settings switch off, and names the built-in theme has (CheckTheme reports those
	 * once, for the theme). Where goes in front of each message.
	 */
	void CheckTokens(const UObject& Object, TConstArrayView<const UPrismTheme*> Themes, const FText& Where, TArray<FIssue>& OutIssues);

	/**
	 * CheckTokens for a style asset. It does not say which theme it is made for: a name that none of Themes has, but another
	 * theme of the project does, belongs to a design for that one (a Theme Override, a theme set from Blueprint) and is not
	 * reported. FindOthers loads those, and is asked only when a name is missing.
	 */
	void CheckStyle(const UPrismStyleAsset& Style, TConstArrayView<const UPrismTheme*> Themes, TFunctionRef<TArray<const UPrismTheme*>()> FindOthers, TArray<FIssue>& OutIssues);

	/** CheckTokens for a Widget Blueprint's defaults, widgets and UI components, each with the theme override above it. */
	void CheckWidgetBlueprint(const UWidgetBlueprint& Blueprint, TArray<FIssue>& OutIssues);
}
