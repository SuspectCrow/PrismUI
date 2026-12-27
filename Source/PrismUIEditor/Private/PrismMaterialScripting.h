#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "PrismMaterialScripting.generated.h"

class UMaterial;
class UMaterialExpression;

/**
 * Material graph steps the Prism material scripts (Tools/Python/prism_create_*_materials.py) need and the engine's
 * Python API does not offer.
 */
UCLASS()
class UPrismMaterialScripting : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Connects an expression's output to one of the material's Customized UV inputs. MaterialEditingLibrary cannot: the
	 * Customized UV values of EMaterialProperty are hidden from Python. Set Num Customized UVs above UVIndex first.
	 * False when the index is out of range or an argument is missing.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Material Scripting", meta = (DevelopmentOnly))
	static bool ConnectCustomizedUV(UMaterial* Material, UMaterialExpression* From, int32 OutputIndex, int32 UVIndex);
};
