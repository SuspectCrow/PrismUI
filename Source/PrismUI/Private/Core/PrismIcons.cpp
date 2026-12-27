#include "Core/PrismIcons.h"

#include "Core/PrismTheme.h"
#include "Engine/Texture.h"
#include "Materials/Material.h"

PrismIcons::FResolved PrismIcons::Resolve(const UPrismTheme& Theme, FName Id)
{
	FResolved Result;
	const TSoftObjectPtr<UObject>* Icon = Theme.FindIcon(Id);
	if (!Icon)
	{
		Result.bMissing = true;
		Result.Problem = FString::Printf(TEXT("Id=%s Result=UnknownIcon Theme=%s: not in this theme's Icons list, drawn as a checkerboard. The designer uses Project Settings > Prism UI > Default Theme"),
			*Id.ToString(), *Theme.GetName());
	}
	else if (Icon->IsNull())
	{
		Result.bMissing = true;
		Result.Problem = FString::Printf(TEXT("Id=%s Result=EmptyIcon: the theme's entry has no asset, drawn as a checkerboard"), *Id.ToString());
	}
	else if (UObject* Asset = Icon->Get())
	{
		Result = ResolveAsset(Asset);
		if (Result.bMissing)
		{
			Result.Problem = FString::Printf(TEXT("Id=%s %s"), *Id.ToString(), *Result.Problem);
		}
	}
	// Else still loading: the theme's load tells its widgets when it arrives.
	return Result;
}

PrismIcons::FResolved PrismIcons::ResolveAsset(UObject* Asset)
{
	FResolved Result;
	if (const UTexture* Texture = Cast<UTexture>(Asset))
	{
		const float Height = Texture->GetSurfaceHeight();
		Result.Aspect = Height > 0.f ? Texture->GetSurfaceWidth() / Height : 1.f;
		Result.Resource = Asset;
		return Result;
	}
	const UMaterialInterface* Material = Cast<UMaterialInterface>(Asset);
	if (Material && IsUIMaterial(*Material))
	{
		Result.Resource = Asset;
		return Result;
	}
	Result.bMissing = true;
	Result.Problem = Material
		? FString::Printf(TEXT("Asset=%s Result=NotUIMaterial: set its Material Domain to User Interface, drawn as a checkerboard"), *Asset->GetPathName())
		: FString::Printf(TEXT("Asset=%s Result=NotAnImage: needs a texture or a material, drawn as a checkerboard"), *GetPathNameSafe(Asset));
	return Result;
}

bool PrismIcons::IsUIMaterial(const UMaterialInterface& Material)
{
	// Slate draws only User Interface materials; it draws nothing for any other.
	const UMaterial* BaseMaterial = Material.GetMaterial();
	return BaseMaterial && BaseMaterial->MaterialDomain == MD_UI;
}
