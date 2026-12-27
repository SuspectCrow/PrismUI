#pragma once

#include "CoreMinimal.h"

#include "PrismTextMaterial.generated.h"

/*
 * Choices of the Prism text image material, /PrismUI/Materials/M_PrismTextImage. Its Mode parameter shows these names
 * as a list in the material instance editor. The values must match PrismTextImageUV in
 * Plugins/PrismUI/Shaders/Private/PrismText.ush.
 */

UENUM()
enum class EPrismTextImageMode : uint8
{
	/** One image over each line: across it by letter order, down from the top of the line to its bottom. */
	Stretch = 0,
	/** The image repeats every Tile Width x Tile Height pixels of the screen; it stays put when the text moves. */
	Tile = 1
};
