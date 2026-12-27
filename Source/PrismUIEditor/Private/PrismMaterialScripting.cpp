#include "PrismMaterialScripting.h"

#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"

bool UPrismMaterialScripting::ConnectCustomizedUV(UMaterial* Material, UMaterialExpression* From, int32 OutputIndex, int32 UVIndex)
{
	if (!IsValid(Material) || !IsValid(From) || !Material->GetEditorOnlyData())
	{
		return false;
	}
	FVector2MaterialInput* Inputs = Material->GetEditorOnlyData()->CustomizedUVs;
	constexpr int32 Count = UE_ARRAY_COUNT(Material->GetEditorOnlyData()->CustomizedUVs);
	if (UVIndex < 0 || UVIndex >= Count || UVIndex >= Material->NumCustomizedUVs || !From->GetOutputs().IsValidIndex(OutputIndex))
	{
		return false;
	}
	Material->Modify();
	Inputs[UVIndex].Connect(OutputIndex, From);
	return true;
}
