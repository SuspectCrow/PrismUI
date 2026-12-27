#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"

namespace PrismNativeTree
{
	/** True for a widget whose class is C++ only: no Blueprint made it, so its content is what the class builds. */
	inline bool IsNativeClass(const UUserWidget& Widget)
	{
		return Cast<UWidgetBlueprintGeneratedClass>(Widget.GetClass()) == nullptr;
	}

	/**
	 * Gives a user widget that has no Blueprint an empty widget tree, so it can build its content in C++.
	 *
	 * Call it at the start of Initialize, before the base class: that is when the engine takes the tree's root (and
	 * when CommonUI wraps it in its internal button). Returns true when a tree was created and is waiting to be
	 * filled; false for Blueprint classes, class default objects and widgets that already have a tree.
	 */
	inline bool CreateIfNative(UUserWidget& Widget)
	{
		const bool bIsNativeClass = IsNativeClass(Widget);
		if (bIsNativeClass && !Widget.WidgetTree && !Widget.HasAnyFlags(RF_ClassDefaultObject))
		{
			Widget.WidgetTree = NewObject<UWidgetTree>(&Widget, TEXT("WidgetTree"), RF_Transient);
			return true;
		}
		return false;
	}
}
