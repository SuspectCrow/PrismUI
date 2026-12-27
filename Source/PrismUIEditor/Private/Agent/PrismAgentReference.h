#pragma once

#include "CoreMinimal.h"

/**
 * The reference pages of the guide for AI agents (Plugins/PrismUI/AI), written from the code: a page for each class and struct
 * of Prism UI with its settings, functions, events and their comments, an index of them, and the tokens of the built-in
 * theme. GUIDE.md beside them is written by hand.
 */
namespace PrismAgentReference
{
	/** The AI folder of the plugin. */
	FString GetFolder();

	/** Every page as it should be: its path in the folder, and its text. */
	TMap<FString, FString> Build();

	/** The pages in the folder that are missing, differ from the code, or belong to nothing any more. */
	TArray<FString> FindStale(const TMap<FString, FString>& Pages);
}
