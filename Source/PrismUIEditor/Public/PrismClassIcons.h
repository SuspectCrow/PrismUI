#pragma once

#include "CoreMinimal.h"

class FSlateStyleSet;

/** Icons of Prism's widgets and assets in the palette, the hierarchy, the Content Browser and its Add menu. */
namespace PrismClassIcons
{
	/**
	 * Adds the pictures of a plugin's Icons folder to a style: Classes/Button.svg is the icon of UPrismButton, and its large
	 * picture too unless Thumbnails has one of that name, drawn with thinner lines. The engine looks them up by the class's
	 * name in every registered style, then by its parent's.
	 */
	PRISMUIEDITOR_API void Add(FSlateStyleSet& Style, const FString& Folder);
}
