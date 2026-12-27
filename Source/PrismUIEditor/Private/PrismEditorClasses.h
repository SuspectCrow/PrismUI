#pragma once

#include "CoreMinimal.h"

/** Tells Prism's own classes from the engine's and the project's. */
namespace PrismEditorClasses
{
	/** Declared by Prism itself, not by a child of a Prism class. */
	bool IsPrism(const UStruct* Struct);

	/** The class itself or its nearest parent that Prism declares. Null for a class with nothing of Prism's. */
	const UClass* FindPrismClass(const UClass* Class);
}
