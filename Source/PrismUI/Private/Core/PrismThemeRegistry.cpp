#include "Core/PrismThemeRegistry.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "Blueprint/UserWidget.h"
#include "Components/PanelWidget.h"
#include "Components/Widget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismStats.h"
#include "Core/PrismThemeAssets.h"
#include "Core/PrismThemeSubsystem.h"
#include "Core/PrismUISettings.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"

namespace PrismThemeRegistryPrivate
{
	/** A set, not a multicast delegate: adding and removing thousands of widgets has to stay O(1) each. */
	TSet<TWeakObjectPtr<UWidget>>& GetWidgets()
	{
		static TSet<TWeakObjectPtr<UWidget>> Widgets;
		return Widgets;
	}

	/** Deeper than any real widget tree; stops a malformed parent chain from looping forever. */
	constexpr int32 MaxAncestorDepth = 128;

#if WITH_EDITOR
	FPrismThemeRegistry::FFindPreviewTheme PreviewThemeFinder;
#endif
}

#if WITH_EDITOR
void FPrismThemeRegistry::SetPreviewThemeFinder(FFindPreviewTheme Finder)
{
	PrismThemeRegistryPrivate::PreviewThemeFinder = MoveTemp(Finder);
}

TArray<const UPrismTheme*> FPrismThemeRegistry::LoadAllThemes()
{
	TArray<FAssetData> Assets;
	IAssetRegistry::GetChecked().GetAssetsByClass(UPrismTheme::StaticClass()->GetClassPathName(), Assets, /*bSearchSubClasses*/ true);
	TArray<const UPrismTheme*> Themes;
	for (const FAssetData& Asset : Assets)
	{
		if (const UPrismTheme* Theme = Cast<UPrismTheme>(Asset.GetAsset()))
		{
			Themes.AddUnique(Theme);
		}
	}
	return Themes;
}
#endif

UPrismTheme* FPrismThemeRegistry::GetDefaultTheme()
{
	const UPrismUISettings* Settings = GetDefault<UPrismUISettings>();
	if (Settings && !Settings->DefaultTheme.IsNull())
	{
		if (UPrismTheme* Loaded = Settings->DefaultTheme.Get())
		{
			return Loaded;
		}
		// The theme asset is small (its fonts are soft references), so loading it in place is not a hitch worth an
		// async round trip. Not possible in the middle of garbage collection or off the game thread.
		if (IsInGameThread() && !IsGarbageCollecting())
		{
			if (UPrismTheme* Loaded = Settings->DefaultTheme.LoadSynchronous())
			{
				return Loaded;
			}
		}
	}
	return UPrismTheme::GetBuiltInTheme();
}

UPrismTheme* FPrismThemeRegistry::ResolveTheme(const UWidget* Widget)
{
	UPrismTheme* Theme = nullptr;
	bool bHasGameInstance = false;

	if (Widget)
	{
		// A theme override applies to the widget that has it and to everything inside it.
		const UWidget* Current = Widget;
		const UWidget* Outermost = Widget;
		for (int32 Depth = 0; Current && !Theme && Depth < PrismThemeRegistryPrivate::MaxAncestorDepth; ++Depth)
		{
			if (const IPrismThemedWidget* Themed = Cast<IPrismThemedWidget>(const_cast<UWidget*>(Current)))
			{
				Theme = Themed->GetThemeOverride();
			}
			Outermost = Current;
			Current = GetThemeParent(Current);
		}

		const UGameInstance* GameInstance = Widget->GetGameInstance();
		bHasGameInstance = GameInstance != nullptr;
		if (!Theme && GameInstance)
		{
			if (const UPrismThemeSubsystem* Subsystem = GameInstance->GetSubsystem<UPrismThemeSubsystem>())
			{
				Theme = Subsystem->GetPlayerTheme(Widget->GetOwningLocalPlayer());
			}
		}
#if WITH_EDITOR
		if (!Theme && !GameInstance && PrismThemeRegistryPrivate::PreviewThemeFinder)
		{
			if (const UUserWidget* Root = Cast<UUserWidget>(Outermost))
			{
				Theme = PrismThemeRegistryPrivate::PreviewThemeFinder(*Root);
			}
		}
#endif
	}

	if (!Theme)
	{
		Theme = GetDefaultTheme();
	}

	// In a game the fonts stream in and widgets resolve again when they arrive. In the designer there is no frame to
	// wait for, so they are loaded on the spot.
	FPrismThemeAssets::Ensure(Theme, /*bAllowSyncLoad*/ !bHasGameInstance && GIsEditor);
	return Theme;
}

const UWidget* FPrismThemeRegistry::GetThemeParent(const UWidget* Widget)
{
	if (!Widget)
	{
		return nullptr;
	}
	if (const IPrismThemedWidget* Themed = Cast<IPrismThemedWidget>(const_cast<UWidget*>(Widget)))
	{
		if (const UWidget* Owner = Themed->GetThemeParent())
		{
			return Owner;
		}
	}
	if (const UWidget* ParentWidget = Widget->GetParent())
	{
		return ParentWidget;
	}
	// The root of a user widget's tree has no panel parent: continue with the user widget that owns it.
	return Widget->GetTypedOuter<UUserWidget>();
}

void FPrismThemeRegistry::Register(UWidget* Widget)
{
	if (Widget)
	{
		PrismThemeRegistryPrivate::GetWidgets().Add(Widget);
	}
}

void FPrismThemeRegistry::Unregister(UWidget* Widget)
{
	if (Widget)
	{
		PrismThemeRegistryPrivate::GetWidgets().Remove(Widget);
	}
}

void FPrismThemeRegistry::BroadcastThemeChanged()
{
	PRISM_SCOPE_CYCLE(STAT_PrismThemeBroadcast, "PrismUI.ThemeBroadcast");
	INC_DWORD_STAT(STAT_PrismThemeBroadcasts);
	TSet<TWeakObjectPtr<UWidget>>& Widgets = PrismThemeRegistryPrivate::GetWidgets();

	// A handler may register or unregister widgets, so iterate over a copy. Stale entries are dropped on the way.
	TArray<TWeakObjectPtr<UWidget>> Snapshot = Widgets.Array();
	for (const TWeakObjectPtr<UWidget>& WeakWidget : Snapshot)
	{
		UWidget* Widget = WeakWidget.Get();
		if (!Widget)
		{
			Widgets.Remove(WeakWidget);
			continue;
		}
		if (IPrismThemedWidget* Themed = Cast<IPrismThemedWidget>(Widget))
		{
			INC_DWORD_STAT(STAT_PrismThemeWidgetsTold);
			Themed->HandleThemeChanged();
		}
	}
}

void FPrismThemeRegistry::BroadcastThemeChanged(const UWidget* Root)
{
	if (!Root)
	{
		return;
	}
	PRISM_SCOPE_CYCLE(STAT_PrismThemeBroadcast, "PrismUI.ThemeBroadcast");
	INC_DWORD_STAT(STAT_PrismThemeBroadcasts);
	TSet<TWeakObjectPtr<UWidget>>& Widgets = PrismThemeRegistryPrivate::GetWidgets();

	// Walking up from each widget costs a few pointer reads; telling a widget costs a style refresh, which is what the
	// widgets outside Root are spared. A handler may register or unregister widgets, so iterate over a copy.
	TArray<TWeakObjectPtr<UWidget>> Snapshot = Widgets.Array();
	for (const TWeakObjectPtr<UWidget>& WeakWidget : Snapshot)
	{
		UWidget* Widget = WeakWidget.Get();
		if (!Widget)
		{
			Widgets.Remove(WeakWidget);
			continue;
		}
		bool bInside = false;
		const UWidget* Current = Widget;
		for (int32 Depth = 0; Current && !bInside && Depth < PrismThemeRegistryPrivate::MaxAncestorDepth; ++Depth)
		{
			bInside = Current == Root;
			Current = GetThemeParent(Current);
		}
		IPrismThemedWidget* Themed = bInside ? Cast<IPrismThemedWidget>(Widget) : nullptr;
		if (Themed)
		{
			INC_DWORD_STAT(STAT_PrismThemeWidgetsTold);
			Themed->HandleThemeChanged();
		}
	}
}

int32 FPrismThemeRegistry::GetNumRegisteredWidgets()
{
	return PrismThemeRegistryPrivate::GetWidgets().Num();
}

FPrismThemeBinding::~FPrismThemeBinding()
{
	Unbind();
}

void FPrismThemeBinding::Bind(UWidget* Widget)
{
	if (BoundWidget.Get() == Widget)
	{
		return;
	}
	Unbind();
	BoundWidget = Widget;
	FPrismThemeRegistry::Register(Widget);
}

void FPrismThemeBinding::Unbind()
{
	if (UWidget* Widget = BoundWidget.Get())
	{
		FPrismThemeRegistry::Unregister(Widget);
	}
	BoundWidget.Reset();
	SyncedOverride.Reset();
	bOverrideSynced = false;
}

void FPrismThemeBinding::SyncThemeOverride(const UPrismTheme* ThemeOverride)
{
	if (!BoundWidget.IsValid())
	{
		return;
	}
	const bool bChanged = bOverrideSynced && SyncedOverride.Get() != ThemeOverride;
	SyncedOverride = ThemeOverride;
	bOverrideSynced = true;
	if (bChanged)
	{
		FPrismThemeRegistry::BroadcastThemeChanged(BoundWidget.Get());
	}
}
