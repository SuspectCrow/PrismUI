#pragma once

#include "CoreMinimal.h"

class FPropertyEditorModule;

/**
 * The section buttons at the top of a Prism asset's Details: one for each of its categories, and All. The buttons are the
 * engine's; it draws them where a panel asks for them, which FPrismAssetEditor does.
 */
namespace PrismSections
{
	void Register(FPropertyEditorModule& PropertyEditor);
	void Unregister(FPropertyEditorModule& PropertyEditor);
}
