#include "Core/PrismThemeSubsystem.h"

#include "Core/PrismTheme.h"
#include "Core/PrismThemeAssets.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "PrismUIModule.h"

UPrismThemeSubsystem* UPrismThemeSubsystem::Get(const UObject* WorldContextObject)
{
	if (!GEngine || !WorldContextObject)
	{
		return nullptr;
	}
	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UPrismThemeSubsystem>() : nullptr;
}

void UPrismThemeSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Start streaming the default theme's fonts now, so they are usually in memory before the first widget is built.
	FPrismThemeAssets::Ensure(GetActiveTheme(), /*bAllowSyncLoad*/ false);
}

void UPrismThemeSubsystem::Deinitialize()
{
	ActiveTheme = nullptr;
	PlayerThemes.Empty();
	Super::Deinitialize();
}

void UPrismThemeSubsystem::SetActiveTheme(UPrismTheme* NewTheme)
{
	if (ActiveTheme == NewTheme)
	{
		return;
	}
	ActiveTheme = NewTheme;
	UPrismTheme* Effective = GetActiveTheme();
	UE_LOG(LogPrismUI, Log, TEXT("[Theme] SetActiveTheme Theme=%s"), *GetNameSafe(Effective));

	FPrismThemeAssets::Ensure(Effective, /*bAllowSyncLoad*/ false);
	FPrismThemeRegistry::BroadcastThemeChanged();
	OnThemeChanged.Broadcast(Effective, nullptr);
}

UPrismTheme* UPrismThemeSubsystem::GetActiveTheme() const
{
	return ActiveTheme ? ActiveTheme.Get() : FPrismThemeRegistry::GetDefaultTheme();
}

void UPrismThemeSubsystem::SetPlayerTheme(ULocalPlayer* Player, UPrismTheme* NewTheme)
{
	if (!Player)
	{
		return;
	}
	const TObjectPtr<UPrismTheme>* Existing = PlayerThemes.Find(Player);
	if ((Existing ? Existing->Get() : nullptr) == NewTheme)
	{
		return;
	}

	if (NewTheme)
	{
		PlayerThemes.Add(Player, NewTheme);
	}
	else
	{
		PlayerThemes.Remove(Player);
	}
	UPrismTheme* Effective = GetPlayerTheme(Player);
	UE_LOG(LogPrismUI, Log, TEXT("[Theme] SetPlayerTheme Player=%s Theme=%s"), *GetNameSafe(Player), *GetNameSafe(Effective));

	FPrismThemeAssets::Ensure(Effective, /*bAllowSyncLoad*/ false);
	FPrismThemeRegistry::BroadcastThemeChanged();
	OnThemeChanged.Broadcast(Effective, Player);
}

UPrismTheme* UPrismThemeSubsystem::GetPlayerTheme(const ULocalPlayer* Player) const
{
	if (Player)
	{
		if (const TObjectPtr<UPrismTheme>* Found = PlayerThemes.Find(const_cast<ULocalPlayer*>(Player)))
		{
			if (*Found)
			{
				return Found->Get();
			}
		}
	}
	return GetActiveTheme();
}
