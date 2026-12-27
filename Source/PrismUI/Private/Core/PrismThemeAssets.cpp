#include "Core/PrismThemeAssets.h"

#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "PrismUIModule.h"

namespace PrismThemeAssetsPrivate
{
	/** An active handle keeps its assets in memory, so the fonts stay loaded for as long as the entry exists. */
	TMap<TWeakObjectPtr<const UPrismTheme>, TSharedPtr<FStreamableHandle>>& GetHandles()
	{
		static TMap<TWeakObjectPtr<const UPrismTheme>, TSharedPtr<FStreamableHandle>> Handles;
		return Handles;
	}

	/**
	 * Assets a finished load did not bring: deleted, or not in the package. Asked for again on every look at the theme,
	 * each answer would send the widgets back to the theme, frame after frame.
	 */
	TSet<FSoftObjectPath>& GetUnloadable()
	{
		static TSet<FSoftObjectPath> Unloadable;
		return Unloadable;
	}

	void NoteUnloadable(const TArray<FSoftObjectPath>& Requested)
	{
		for (const FSoftObjectPath& Path : Requested)
		{
			if (!Path.ResolveObject() && !GetUnloadable().Contains(Path))
			{
				GetUnloadable().Add(Path);
				UE_LOG(LogPrismUI, Warning, TEXT("[Theme] Asset=%s Result=NotLoaded: a theme names it, but it is not there. Text uses the default font, an icon or a sound is left out, a widget keeps its own look."), *Path.ToString());
			}
		}
	}

	void DropStaleEntries()
	{
		for (auto It = GetHandles().CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				if (It.Value().IsValid())
				{
					It.Value()->ReleaseHandle();
				}
				It.RemoveCurrent();
			}
		}
	}
}

void FPrismThemeAssets::Ensure(const UPrismTheme* Theme, bool bAllowSyncLoad)
{
	using namespace PrismThemeAssetsPrivate;

	if (!Theme || !IsInGameThread() || IsGarbageCollecting())
	{
		return;
	}

	TArray<FSoftObjectPath> Missing;
	Theme->GatherSoftAssets(Missing, /*bOnlyUnloaded*/ true);
	const auto IsUnloadable = [](const FSoftObjectPath& Path) { return GetUnloadable().Contains(Path); };
	Missing.RemoveAll(IsUnloadable);
	if (Missing.Num() == 0)
	{
		return;
	}

	// Request every asset of the theme, not only the missing ones: the handle is what keeps them in memory, and a
	// handle for part of the list would let the rest be collected and requested again.
	TArray<FSoftObjectPath> All;
	Theme->GatherSoftAssets(All, /*bOnlyUnloaded*/ false);
	All.RemoveAll(IsUnloadable);

	TMap<TWeakObjectPtr<const UPrismTheme>, TSharedPtr<FStreamableHandle>>& Handles = GetHandles();
	if (const TSharedPtr<FStreamableHandle>* Existing = Handles.Find(Theme))
	{
		if (Existing->IsValid() && (*Existing)->IsLoadingInProgress() && !bAllowSyncLoad)
		{
			// Already on its way.
			return;
		}
	}
	DropStaleEntries();

	if (!UAssetManager::IsInitialized())
	{
		// Very early start-up or a commandlet without an asset manager: nothing to stream with.
		if (bAllowSyncLoad)
		{
			for (const FSoftObjectPath& Path : Missing)
			{
				Path.TryLoad();
			}
			NoteUnloadable(Missing);
		}
		return;
	}

	FStreamableManager& Streamable = UAssetManager::GetStreamableManager();
	if (bAllowSyncLoad)
	{
		Handles.Add(Theme, Streamable.RequestSyncLoad(All));
		NoteUnloadable(Missing);
		return;
	}

	Handles.Add(Theme, Streamable.RequestAsyncLoad(All, FStreamableDelegate::CreateLambda([Missing]
	{
		NoteUnloadable(Missing);
		FPrismThemeRegistry::BroadcastThemeChanged();
	})));
}

void FPrismThemeAssets::ReleaseAll()
{
	// Dropping the last reference releases a handle. Not calling ReleaseHandle here on purpose: at engine exit the
	// streamable manager the handles belong to may already be gone.
	PrismThemeAssetsPrivate::GetHandles().Empty();
}
