#include "Fill/PrismMaterialEdit.h"

#include "Editor.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceConstant.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "PrismMaterialEdit"

namespace PrismMaterialEditPrivate
{
	/** What the material editor writes for a parameter without a group. */
	const TCHAR* NoGroup = TEXT("None");

	FText GetTitle(const FPrismMaterialParameter& Parameter)
	{
		return FText::Format(LOCTEXT("Edit", "Edit Material {0}"), FText::FromName(Parameter.Info.Name));
	}
}

FPrismMaterialEdit::FPrismMaterialEdit(UMaterialInterface& InMaterial)
	: Material(&InMaterial)
	, Instance(Cast<UMaterialInstanceConstant>(&InMaterial))
{
	for (const EMaterialParameterType Type : { EMaterialParameterType::Scalar, EMaterialParameterType::Vector, EMaterialParameterType::Texture, EMaterialParameterType::StaticSwitch })
	{
		TMap<FMaterialParameterInfo, FMaterialParameterMetadata> Found;
		InMaterial.GetAllParametersOfType(Type, Found);
		for (const auto& [Info, Data] : Found)
		{
			FPrismMaterialParameter& Parameter = Parameters.AddDefaulted_GetRef();
			Parameter.Type = Type;
			Parameter.Info = Info;
			Parameter.Group = Data.Group == PrismMaterialEditPrivate::NoGroup ? FName() : Data.Group;
			Parameter.Tooltip = FText::FromString(Data.Description);
			Parameter.SortPriority = Data.SortPriority;
			Parameter.Min = Data.ScalarMin;
			Parameter.Max = Data.ScalarMax;
			Parameter.Choices = Cast<UEnum>(Data.ScalarEnumeration.LoadSynchronous());
		}
	}
	// A group stands where its first setting would.
	TMap<FName, int32> GroupPriority;
	for (const FPrismMaterialParameter& Parameter : Parameters)
	{
		int32& Priority = GroupPriority.FindOrAdd(Parameter.Group, MAX_int32);
		Priority = FMath::Min(Priority, Parameter.SortPriority);
	}
	Parameters.Sort([&GroupPriority](const FPrismMaterialParameter& A, const FPrismMaterialParameter& B)
	{
		if (A.Group != B.Group)
		{
			const int32 First = GroupPriority[A.Group];
			const int32 Second = GroupPriority[B.Group];
			return First != Second ? First < Second : A.Group.LexicalLess(B.Group);
		}
		return A.SortPriority != B.SortPriority ? A.SortPriority < B.SortPriority : A.Info.Name.LexicalLess(B.Info.Name);
	});
}

FPrismMaterialEdit::~FPrismMaterialEdit()
{
	End();
}

float FPrismMaterialEdit::GetNumber(const FPrismMaterialParameter& Parameter) const
{
	float Value = 0.f;
	if (Material.IsValid())
	{
		Material->GetScalarParameterValue(Parameter.Info, Value);
	}
	return Value;
}

FLinearColor FPrismMaterialEdit::GetColor(const FPrismMaterialParameter& Parameter) const
{
	FLinearColor Value = FLinearColor::Black;
	if (Material.IsValid())
	{
		Material->GetVectorParameterValue(Parameter.Info, Value);
	}
	return Value;
}

UTexture* FPrismMaterialEdit::GetTexture(const FPrismMaterialParameter& Parameter) const
{
	UTexture* Value = nullptr;
	if (Material.IsValid())
	{
		Material->GetTextureParameterValue(Parameter.Info, Value);
	}
	return Value;
}

bool FPrismMaterialEdit::GetSwitch(const FPrismMaterialParameter& Parameter) const
{
	bool bValue = false;
	FGuid Expression;
	if (Material.IsValid())
	{
		Material->GetStaticSwitchParameterValue(Parameter.Info, bValue, Expression);
	}
	return bValue;
}

void FPrismMaterialEdit::SetNumber(const FPrismMaterialParameter& Parameter, float Value)
{
	Write(Parameter, [&](UMaterialInstanceConstant& Target) { Target.SetScalarParameterValueEditorOnly(Parameter.Info, Value); });
}

void FPrismMaterialEdit::SetColor(const FPrismMaterialParameter& Parameter, const FLinearColor& Value)
{
	Write(Parameter, [&](UMaterialInstanceConstant& Target) { Target.SetVectorParameterValueEditorOnly(Parameter.Info, Value); });
}

void FPrismMaterialEdit::SetTexture(const FPrismMaterialParameter& Parameter, UTexture* Value)
{
	Write(Parameter, [&](UMaterialInstanceConstant& Target) { Target.SetTextureParameterValueEditorOnly(Parameter.Info, Value); });
}

void FPrismMaterialEdit::SetSwitch(const FPrismMaterialParameter& Parameter, bool bValue)
{
	Write(Parameter, [&](UMaterialInstanceConstant& Target)
	{
		Target.SetStaticSwitchParameterValueEditorOnly(Parameter.Info, bValue);
		Target.UpdateStaticPermutation();
	});
}

void FPrismMaterialEdit::Begin(const FPrismMaterialParameter& Parameter)
{
	if (!bDragging && GEditor && Instance.IsValid())
	{
		bDragging = true;
		bChanged = false;
		GEditor->BeginTransaction(PrismMaterialEditPrivate::GetTitle(Parameter));
	}
}

void FPrismMaterialEdit::End()
{
	if (!bDragging)
	{
		return;
	}
	bDragging = false;
	if (bChanged && Instance.IsValid())
	{
		Instance->PostEditChange();
	}
	GEditor->EndTransaction();
}

void FPrismMaterialEdit::Write(const FPrismMaterialParameter& Parameter, TFunctionRef<void(UMaterialInstanceConstant&)> Change)
{
	if (!Instance.IsValid())
	{
		return;
	}
	if (bDragging)
	{
		if (!bChanged)
		{
			// Not at the press: a click that changes nothing must not leave the asset unsaved.
			Instance->Modify();
			bChanged = true;
		}
		Change(*Instance);
		return;
	}
	const FScopedTransaction Transaction(PrismMaterialEditPrivate::GetTitle(Parameter));
	Instance->Modify();
	Change(*Instance);
	Instance->PostEditChange();
}

#undef LOCTEXT_NAMESPACE
