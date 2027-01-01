#pragma once

#include "CoreMinimal.h"

class UPrismTheme;
struct FPrismTokenTable;

/** The names a new token can have that other themes know already, for the Token Editor's form. */
namespace PrismTokenSuggestions
{
	/**
	 * Of the target's parents, the built-in theme and the Others, sorted; for styles also the names widgets look for by
	 * themselves. Without the ones the target has itself.
	 */
	TArray<FName> GetNames(const FPrismTokenTable& Table, const UPrismTheme& Target, TConstArrayView<const UPrismTheme*> Others);

	/** Where the target has a token from now: "Inherited from Prism Dark", or "Not set". */
	FText GetStatus(const FPrismTokenTable& Table, const UPrismTheme& Target, FName Token);

	/** What a style of this name has to be: the class its widget uses for a default name, any style for another one. */
	const UClass* GetAssetClass(const FPrismTokenTable& Table, FName Token);
}
