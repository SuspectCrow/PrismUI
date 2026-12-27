#include "Themes/PrismThemeFamily.h"

#include "AssetToolsModule.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Factories/DataAssetFactory.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "UObject/Package.h"

namespace PrismThemeFamilyPrivate
{
	constexpr int32 MaxDepth = 32;
	const TCHAR* const ColumnsSection = TEXT("PrismUI.TokenEditorColumns");
	const TCHAR* const PluginRoot = TEXT("/PrismUI/");

	void AddChildren(UPrismTheme& Theme, const TArray<UPrismTheme*>& All, TArray<UPrismTheme*>& Family)
	{
		for (UPrismTheme* Child : All)
		{
			if (Child->Parent == &Theme && !Family.Contains(Child))
			{
				Family.Add(Child);
				AddChildren(*Child, All, Family);
			}
		}
	}
}

TArray<UPrismTheme*> PrismThemeFamily::GetAll()
{
	TArray<UPrismTheme*> Themes;
	for (const UPrismTheme* Theme : FPrismThemeRegistry::LoadAllThemes())
	{
		Themes.Add(const_cast<UPrismTheme*>(Theme));
	}
	Themes.Sort([](const UPrismTheme& A, const UPrismTheme& B) { return A.GetName() < B.GetName(); });
	return Themes;
}

TArray<UPrismTheme*> PrismThemeFamily::GetParents(const UPrismTheme& Theme)
{
	TArray<UPrismTheme*> Parents;
	UPrismTheme* Current = Theme.Parent;
	for (int32 Depth = 0; Current && Current != &Theme && Depth < PrismThemeFamilyPrivate::MaxDepth && !Parents.Contains(Current); ++Depth, Current = Current->Parent)
	{
		Parents.Insert(Current, 0);
	}
	return Parents;
}

TArray<UPrismTheme*> PrismThemeFamily::GetFamily(UPrismTheme& Theme)
{
	using namespace PrismThemeFamilyPrivate;
	TArray<UPrismTheme*> Family = GetParents(Theme);
	Family.Add(&Theme);
	AddChildren(Theme, GetAll(), Family);
	return Family;
}

TArray<UPrismTheme*> PrismThemeFamily::LoadColumns(UPrismTheme& Theme)
{
	using namespace PrismThemeFamilyPrivate;
	TArray<FString> Paths;
	FString Saved;
	if (GConfig && GConfig->GetString(ColumnsSection, *Theme.GetPathName(), Saved, GEditorPerProjectIni))
	{
		Saved.ParseIntoArray(Paths, TEXT(","));
	}
	TArray<UPrismTheme*> Columns;
	for (const FString& Path : Paths)
	{
		// One deleted since then is left out.
		if (UPrismTheme* Column = Cast<UPrismTheme>(FSoftObjectPath(Path).TryLoad()))
		{
			Columns.AddUnique(Column);
		}
	}
	return Columns.Contains(&Theme) ? Columns : GetFamily(Theme);
}

void PrismThemeFamily::SaveColumns(const UPrismTheme& Theme, TConstArrayView<const UPrismTheme*> Columns)
{
	using namespace PrismThemeFamilyPrivate;
	if (GConfig && IsAsset(Theme))
	{
		const FString Paths = FString::JoinBy(Columns, TEXT(","), [](const UPrismTheme* Column) { return Column->GetPathName(); });
		GConfig->SetString(ColumnsSection, *Theme.GetPathName(), *Paths, GEditorPerProjectIni);
	}
}

FText PrismThemeFamily::GetTitle(const UPrismTheme& Theme)
{
	return Theme.DisplayName.IsEmptyOrWhitespace() ? FText::FromString(Theme.GetName()) : Theme.DisplayName;
}

bool PrismThemeFamily::IsAsset(const UPrismTheme& Theme)
{
	return Theme.IsAsset() && Theme.GetPackage() != GetTransientPackage();
}

TArray<UPrismTheme*> PrismThemeFamily::GetTargets(const UPrismTheme& Theme)
{
	TArray<UPrismTheme*> Targets;
	UPrismTheme* Current = const_cast<UPrismTheme*>(&Theme);
	for (int32 Depth = 0; Current && Depth < PrismThemeFamilyPrivate::MaxDepth; ++Depth, Current = Current->Parent)
	{
		if (IsAsset(*Current))
		{
			Targets.AddUnique(Current);
		}
	}
	return Targets;
}

UPrismTheme* PrismThemeFamily::FindTarget(const UPrismTheme& Theme)
{
	const TArray<UPrismTheme*> Targets = GetTargets(Theme);
	const int32 Own = Targets.FindLastByPredicate([](const UPrismTheme* Target) { return !Target->GetPathName().StartsWith(PrismThemeFamilyPrivate::PluginRoot); });
	return Own != INDEX_NONE ? Targets[Own] : Targets.IsEmpty() ? nullptr : Targets.Last();
}

UPrismTheme* PrismThemeFamily::CreateChild(UPrismTheme& Parent)
{
	UDataAssetFactory* Factory = NewObject<UDataAssetFactory>();
	Factory->DataAssetClass = UPrismTheme::StaticClass();
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get();
	const FString Folder = FPackageName::GetLongPackagePath(Parent.GetPackage()->GetName());
	UPrismTheme* Theme = Cast<UPrismTheme>(AssetTools.CreateAssetWithDialog(Parent.GetName() + TEXT("Variant"), Folder, UPrismTheme::StaticClass(), Factory, NAME_None,
		/*bCallConfigureProperties*/ false));
	if (Theme)
	{
		Theme->Parent = &Parent;
		Theme->MarkPackageDirty();
	}
	return Theme;
}
