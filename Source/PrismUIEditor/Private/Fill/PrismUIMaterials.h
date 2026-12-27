#pragma once

#include "AssetRegistry/AssetData.h"
#include "CoreMinimal.h"

class UMaterialInstanceConstant;
class UMaterialInterface;

/** The materials a fill can be drawn with. */
namespace PrismUIMaterials
{
	/** Prism's ready noises. */
	TArray<FAssetData> FindNoises();
	/** What to call one: MI_PrismNoise_WorleyEdges is Worley Edges. */
	FText GetNoiseName(const FAssetData& Noise);
	/** The project's own materials and instances of the User Interface domain, by name. Nothing is loaded. */
	TArray<FAssetData> FindProjectMaterials();

	/** One of Prism's noises, or an instance of one. */
	bool IsNoise(const UMaterialInterface& Material);

	/** A change of it shows elsewhere too: it is Prism's own, or a saved asset other than User uses it. */
	bool IsShared(const UMaterialInterface& Material, FName User);

	/** A new, unsaved instance of the material: MI_<BaseName>_<material> in Folder. Null when it cannot be made. */
	UMaterialInstanceConstant* MakeOwnCopy(UMaterialInterface& Material, const FString& Folder, const FString& BaseName);
}
