#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UPrismTheme;

/** Finds an icon of a theme and checks that Slate can draw it: for Prism Icon and for Rich Text's <icon> tag. */
namespace PrismIcons
{
	struct FResolved
	{
		/** The texture or material. Null while it is still loading or when Missing. */
		UObject* Resource = nullptr;
		/** Width over height: a texture's own; 1 for a User Interface material or an icon still loading. */
		float Aspect = 1.f;
		/** Draw the checkerboard: the theme lacks the icon, its entry is empty, or its asset is not something Slate draws. */
		bool bMissing = false;
		/** Why it is missing, ready for the log. Empty when it is not. */
		FString Problem;
	};

	/** The icon named Id in the theme or its parents. */
	FResolved Resolve(const UPrismTheme& Theme, FName Id);

	/** A texture or material that is already loaded. Null is missing. */
	FResolved ResolveAsset(UObject* Asset);

	/** Whether Slate can draw the material: its Material Domain is User Interface. */
	PRISMUI_API bool IsUIMaterial(const UMaterialInterface& Material);
}
