#pragma once

#include "CoreMinimal.h"

class FWidgetBlueprintEditor;

/**
 * Duplicate and Paste in the UMG designer while a Prism widget on a Canvas Panel is selected: the copy lands on the widget
 * itself. The engine puts a duplicate at 0,0.
 */
namespace PrismDesignerCopy
{
	void Startup();
	void Shutdown();

	/** Takes over the two commands of one Widget Blueprint editor. Doing it twice changes nothing. */
	void Hook(FWidgetBlueprintEditor& Editor);
}
