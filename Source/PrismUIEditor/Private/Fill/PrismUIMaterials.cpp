#include "Fill/PrismUIMaterials.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Factories/MaterialInstanceConstantFactoryNew.h"
#include "Interfaces/IPluginManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"

namespace PrismUIMaterialsPrivate
{
	const TCHAR* PrismRoot = TEXT("/PrismUI/");
	const TCHAR* GameRoot = TEXT("/Game/");
	const TCHAR* NoiseFolder = TEXT("/PrismUI/Materials");
	const TCHAR* NoisePrefix = TEXT("MI_PrismNoise_");
	/** From grain to cells. One that is not here comes after them. */
	const TCHAR* NoiseOrder[] = { TEXT("Grain"), TEXT("Value"), TEXT("Perlin"), TEXT("Simplex"), TEXT("Worley"), TEXT("WorleyEdges"), TEXT("Spots") };
	const TCHAR* NoiseMaterial = TEXT("/PrismUI/Materials/M_PrismNoise.M_PrismNoise");
	const TCHAR* DomainTag = TEXT("MaterialDomain");
	const TCHAR* ParentTag = TEXT("Parent");
	const TCHAR* InterfaceDomain = TEXT("MD_UI");

	/** In the project's Content or in one of its plugins: not the engine's, not Prism's. */
	bool IsOfProject(const FAssetData& Asset)
	{
		const FString Path = Asset.PackageName.ToString();
		if (Path.StartsWith(GameRoot))
		{
			return true;
		}
		if (Path.StartsWith(PrismRoot))
		{
			return false;
		}
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPluginFromPath(Path);
		return Plugin.IsValid() && Plugin->GetLoadedFrom() == EPluginLoadedFrom::Project;
	}

	void SortByName(TArray<FAssetData>& Assets)
	{
		Assets.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
	}

	/** MI_PrismNoise_Perlin gives Perlin, M_Fog gives Fog. */
	FString GetShortName(const UMaterialInterface& Material)
	{
		FString Name = Material.GetName();
		for (const TCHAR* Prefix : { NoisePrefix, TEXT("MI_"), TEXT("M_") })
		{
			if (Name.RemoveFromStart(Prefix))
			{
				break;
			}
		}
		return Name;
	}
}

TArray<FAssetData> PrismUIMaterials::FindNoises()
{
	using namespace PrismUIMaterialsPrivate;
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByPath(NoiseFolder, Assets);
	Assets.RemoveAll([](const FAssetData& Asset) { return !Asset.AssetName.ToString().StartsWith(NoisePrefix); });
	SortByName(Assets);
	const auto GetPlace = [](const FAssetData& Asset)
	{
		const int32 Place = MakeArrayView(NoiseOrder).IndexOfByPredicate([&Asset](const TCHAR* Name) { return Asset.AssetName.ToString() == FString(NoisePrefix) + Name; });
		return Place == INDEX_NONE ? static_cast<int32>(UE_ARRAY_COUNT(NoiseOrder)) : Place;
	};
	Assets.StableSort([&GetPlace](const FAssetData& A, const FAssetData& B) { return GetPlace(A) < GetPlace(B); });
	return Assets;
}

FText PrismUIMaterials::GetNoiseName(const FAssetData& Noise)
{
	FString Name = Noise.AssetName.ToString();
	Name.RemoveFromStart(PrismUIMaterialsPrivate::NoisePrefix);
	return FText::FromString(FName::NameToDisplayString(Name, false));
}

TArray<FAssetData> PrismUIMaterials::FindProjectMaterials()
{
	using namespace PrismUIMaterialsPrivate;
	const IAssetRegistry& Registry = IAssetRegistry::GetChecked();
	TArray<FAssetData> Found;
	TArray<FAssetData> Materials;
	Registry.GetAssetsByClass(UMaterial::StaticClass()->GetClassPathName(), Materials);
	TSet<FSoftObjectPath> OfInterface;
	for (const FAssetData& Material : Materials)
	{
		if (Material.GetTagValueRef<FString>(DomainTag) == InterfaceDomain)
		{
			OfInterface.Add(Material.GetSoftObjectPath());
			if (IsOfProject(Material))
			{
				Found.Add(Material);
			}
		}
	}

	// An instance has its material's domain, by way of any number of parents.
	TArray<FAssetData> Instances;
	Registry.GetAssetsByClass(UMaterialInstanceConstant::StaticClass()->GetClassPathName(), Instances);
	bool bMore = true;
	while (bMore)
	{
		bMore = false;
		for (int32 Index = Instances.Num() - 1; Index >= 0; --Index)
		{
			const FSoftObjectPath Parent(FPackageName::ExportTextPathToObjectPath(Instances[Index].GetTagValueRef<FString>(ParentTag)));
			if (OfInterface.Contains(Parent))
			{
				OfInterface.Add(Instances[Index].GetSoftObjectPath());
				if (IsOfProject(Instances[Index]))
				{
					Found.Add(Instances[Index]);
				}
				Instances.RemoveAtSwap(Index);
				bMore = true;
			}
		}
	}
	SortByName(Found);
	return Found;
}

bool PrismUIMaterials::IsNoise(const UMaterialInterface& Material)
{
	const UMaterial* Base = Material.GetMaterial();
	return Base && Base->GetPathName() == PrismUIMaterialsPrivate::NoiseMaterial;
}

bool PrismUIMaterials::IsShared(const UMaterialInterface& Material, FName User)
{
	const FName Package = Material.GetPackage()->GetFName();
	if (Package.ToString().StartsWith(PrismUIMaterialsPrivate::PrismRoot))
	{
		return true;
	}
	TArray<FName> Users;
	IAssetRegistry::GetChecked().GetReferencers(Package, Users);
	return Users.ContainsByPredicate([User, Package](FName Other) { return Other != User && Other != Package; });
}

UMaterialInstanceConstant* PrismUIMaterials::MakeOwnCopy(UMaterialInterface& Material, const FString& Folder, const FString& BaseName)
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	const FString Wanted = Folder / FString::Printf(TEXT("MI_%s_%s"), *BaseName, *PrismUIMaterialsPrivate::GetShortName(Material));
	FString PackageName;
	FString AssetName;
	AssetTools.CreateUniqueAssetName(Wanted, FString(), PackageName, AssetName);
	UMaterialInstanceConstantFactoryNew* Factory = NewObject<UMaterialInstanceConstantFactoryNew>();
	Factory->InitialParent = &Material;
	return Cast<UMaterialInstanceConstant>(AssetTools.CreateAsset(AssetName, FPackageName::GetLongPackagePath(PackageName), UMaterialInstanceConstant::StaticClass(), Factory));
}
