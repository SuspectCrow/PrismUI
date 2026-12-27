#include "PrismCookRules.h"

#include "Core/PrismTheme.h"
#include "Core/PrismUISettings.h"
#include "Misc/PackageName.h"
#include "PrismTextureBaker.h"
#include "Rendering/PrismGradientRamp.h"
#include "Slate/SPrismTextShadow.h"
#include "Styles/PrismKeyGlyphs.h"

namespace PrismCookRules
{
	void GatherCodePackages(TArray<FName>& OutPackages)
	{
		OutPackages.Reset();
		OutPackages.Add(FSoftObjectPath(PrismTextShadow::MaskMaterialPath).GetLongPackageFName());
		OutPackages.Add(FSoftObjectPath(PrismTextShadow::InnerMaterialPath).GetLongPackageFName());
		OutPackages.Add(FSoftObjectPath(PrismGradientRamp::TextMaterialPath).GetLongPackageFName());
	}

	void GatherBuiltInThemePackages(const UPrismUISettings& Settings, TArray<FName>& OutPackages)
	{
		OutPackages.Reset();
		if (!Settings.DefaultTheme.IsNull())
		{
			return;
		}
		TArray<FSoftObjectPath> Assets;
		UPrismTheme::GetBuiltInTheme()->GatherSoftAssets(Assets, /*bOnlyUnloaded*/ false);
		for (const FSoftObjectPath& Asset : Assets)
		{
			const FName Package = Asset.GetLongPackageFName();
			// A project may delete the plugin's test sounds; the theme is silent without them.
			if (FPackageName::DoesPackageExist(Package.ToString()))
			{
				OutPackages.AddUnique(Package);
			}
		}
	}

	void GatherSettingsPackages(const UPrismUISettings& Settings, TArray<FName>& OutPackages)
	{
		OutPackages.Reset();
		const auto Add = [&OutPackages](const FSoftObjectPath& Asset, const TCHAR* Setting)
		{
			if (Asset.IsNull())
			{
				return;
			}
			const FName Package = Asset.GetLongPackageFName();
			// An asset deleted since it was chosen: the game falls back to the built-in theme or key names, and the cook is
			// told no package it cannot find.
			if (!FPackageName::DoesPackageExist(Package.ToString()))
			{
				UE_LOG(LogPrismUIEditor, Warning, TEXT("[Cook] Setting=%s Package=%s Result=Missing: left out of the cook; "
					"fix it in Project Settings > Plugins > Prism UI."), Setting, *Package.ToString());
				return;
			}
			OutPackages.AddUnique(Package);
		};
		Add(Settings.DefaultTheme.ToSoftObjectPath(), TEXT("DefaultTheme"));
		for (const TSoftObjectPtr<UPrismTheme>& Theme : Settings.AvailableThemes)
		{
			Add(Theme.ToSoftObjectPath(), TEXT("AvailableThemes"));
		}
		Add(Settings.KeyGlyphs.ToSoftObjectPath(), TEXT("KeyGlyphs"));
	}
}
