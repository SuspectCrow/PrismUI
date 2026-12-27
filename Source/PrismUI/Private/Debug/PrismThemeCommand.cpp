// The console command Prism.Theme: which themes there are, and playing with another one.

#if !UE_BUILD_SHIPPING

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Misc/OutputDevice.h"

namespace PrismThemeCommandPrivate
{
	TArray<FAssetData> FindThemes()
	{
		TArray<FAssetData> Themes;
		if (IAssetRegistry* Registry = IAssetRegistry::Get())
		{
			// A command given at start-up comes before an uncooked game has found its assets.
			if (Registry->IsLoadingAssets())
			{
				Registry->WaitForCompletion();
			}
			Registry->GetAssetsByClass(UPrismTheme::StaticClass()->GetClassPathName(), Themes, true);
		}
		Themes.Sort([](const FAssetData& A, const FAssetData& B) { return A.AssetName.LexicalLess(B.AssetName); });
		return Themes;
	}

	void Run(const TArray<FString>& Args, UWorld* World, FOutputDevice& Output)
	{
		UPrismThemeSubsystem* Subsystem = UPrismThemeSubsystem::Get(World);
		if (!Subsystem)
		{
			Output.Log(TEXT("Prism.Theme works in a running game: start Play first."));
			return;
		}
		if (Args.IsEmpty())
		{
			Output.Logf(TEXT("Theme: %s"), *GetNameSafe(Subsystem->GetActiveTheme()));
			for (const FAssetData& Theme : FindThemes())
			{
				Output.Logf(TEXT("  %s"), *Theme.AssetName.ToString());
			}
			Output.Log(TEXT("Prism.Theme <name, or the end of it> switches; Prism.Theme Default goes back to the project's theme."));
			return;
		}

		const FString& Name = Args[0];
		if (Name.Equals(TEXT("Default"), ESearchCase::IgnoreCase))
		{
			Subsystem->SetActiveTheme(nullptr);
		}
		else
		{
			TArray<FAssetData> Matches = FindThemes().FilterByPredicate([&Name](const FAssetData& Theme) { return Theme.AssetName.ToString().EndsWith(Name, ESearchCase::IgnoreCase); });
			// The whole name of one theme can be the end of another's.
			const FAssetData* Match = Matches.FindByPredicate([&Name](const FAssetData& Theme) { return Theme.AssetName.ToString().Equals(Name, ESearchCase::IgnoreCase); });
			Match = Match || Matches.Num() != 1 ? Match : &Matches[0];
			if (!Match)
			{
				const FString Names = FString::JoinBy(Matches, TEXT(", "), [](const FAssetData& Theme) { return Theme.AssetName.ToString(); });
				Output.Logf(TEXT("%s"), Matches.IsEmpty() ? *FString::Printf(TEXT("There is no theme named %s. Prism.Theme lists them."), *Name)
					: *FString::Printf(TEXT("There is more than one theme named %s: %s. Type more of the name."), *Name, *Names));
				return;
			}
			UPrismTheme* Theme = Cast<UPrismTheme>(Match->GetAsset());
			if (!Theme)
			{
				Output.Logf(TEXT("%s cannot be loaded."), *Match->GetObjectPathString());
				return;
			}
			Subsystem->SetActiveTheme(Theme);
		}
		Output.Logf(TEXT("Theme: %s"), *GetNameSafe(Subsystem->GetActiveTheme()));
	}

	FAutoConsoleCommandWithWorldArgsAndOutputDevice Command(
		TEXT("Prism.Theme"),
		TEXT("Prism.Theme lists the themes. Prism.Theme <name, or the end of it> gives the running game that theme; Default is the project's."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&Run));
}

#endif
