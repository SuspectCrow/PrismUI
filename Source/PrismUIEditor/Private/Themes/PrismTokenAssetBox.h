#pragma once

#include "CoreMinimal.h"
#include "Misc/Attribute.h"

class SWidget;
struct FPrismTokenTable;

/** The box that picks the asset of a gradient, icon, sound or style token. */
namespace PrismTokenAssetBox
{
	/** Of a kind whose AssetClass is set. An icon takes a texture or a material. Class: offers only this one of the kind's. */
	TSharedRef<SWidget> Make(const FPrismTokenTable& Table, TAttribute<FString> Path, TFunction<void(const FSoftObjectPath&)> Set, const UClass* Class = nullptr);
}
