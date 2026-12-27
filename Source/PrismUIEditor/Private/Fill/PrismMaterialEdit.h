#pragma once

#include "CoreMinimal.h"
#include "Materials/MaterialParameters.h"

class UEnum;
class UMaterialInstanceConstant;
class UMaterialInterface;
class UTexture;

/** One of a material's settings, as its author named, grouped and described it. */
struct FPrismMaterialParameter
{
	EMaterialParameterType Type = EMaterialParameterType::Scalar;
	FMaterialParameterInfo Info;
	FName Group;
	FText Tooltip;
	int32 SortPriority = 0;
	/** A number's slider. The same number twice: it has none. */
	float Min = 0.f;
	float Max = 0.f;
	/** The names of a number's values, for one that is a choice. */
	TWeakObjectPtr<const UEnum> Choices;
};

/** Reads and writes the parameters of a material instance. A drag is one undo step. */
class FPrismMaterialEdit
{
public:
	explicit FPrismMaterialEdit(UMaterialInterface& InMaterial);
	~FPrismMaterialEdit();
	UE_NONCOPYABLE(FPrismMaterialEdit)

	/** Numbers, colours, textures and switches, each group together, in the order the author gave them. */
	const TArray<FPrismMaterialParameter>& GetParameters() const { return Parameters; }

	/** False for a material that is not an instance: its numbers are part of its graph. */
	bool CanEdit() const { return Instance.IsValid(); }

	float GetNumber(const FPrismMaterialParameter& Parameter) const;
	FLinearColor GetColor(const FPrismMaterialParameter& Parameter) const;
	UTexture* GetTexture(const FPrismMaterialParameter& Parameter) const;
	bool GetSwitch(const FPrismMaterialParameter& Parameter) const;

	void SetNumber(const FPrismMaterialParameter& Parameter, float Value);
	void SetColor(const FPrismMaterialParameter& Parameter, const FLinearColor& Value);
	void SetTexture(const FPrismMaterialParameter& Parameter, UTexture* Value);
	/** Compiles the material for the new value. */
	void SetSwitch(const FPrismMaterialParameter& Parameter, bool bValue);

	void Begin(const FPrismMaterialParameter& Parameter);
	void End();

private:
	/** A change of its own, or a step of the drag that goes on. */
	void Write(const FPrismMaterialParameter& Parameter, TFunctionRef<void(UMaterialInstanceConstant&)> Change);

	TWeakObjectPtr<UMaterialInterface> Material;
	TWeakObjectPtr<UMaterialInstanceConstant> Instance;
	TArray<FPrismMaterialParameter> Parameters;
	bool bDragging = false;
	bool bChanged = false;
};
