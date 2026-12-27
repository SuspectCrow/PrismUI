#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PrismThemeRegistry.generated.h"

class UPrismTheme;
class UUserWidget;
class UWidget;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UPrismThemedWidget : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by every widget that reads values from a theme.
 *
 * A themed widget resolves its tokens when it is built and again whenever HandleThemeChanged is called. To take part,
 * a widget registers with FPrismThemeRegistry while it has Slate resources (see FPrismThemeBinding for the usual way).
 */
class PRISMUI_API IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/** A theme set on this widget. It applies to the widget and to every themed widget inside it. */
	virtual UPrismTheme* GetThemeOverride() const { return nullptr; }

	/**
	 * For a widget that is not placed inside the tree it belongs to (a popup on the viewport, such as a tooltip): the
	 * widget it belongs to. Its theme, overrides included, is then found from there. Null for widgets in a tree.
	 */
	virtual const UWidget* GetThemeParent() const { return nullptr; }

	/** Called when the theme this widget resolves to may have changed. Resolve tokens again and update Slate. */
	virtual void HandleThemeChanged() = 0;
};

/**
 * Finds the theme of a widget and tells themed widgets when themes change.
 *
 * There is no global "current theme" here: a widget's theme depends on where it is (a theme override on itself or an
 * ancestor), who owns it (a theme set for its local player, so split-screen players can differ) and its game instance.
 */
class PRISMUI_API FPrismThemeRegistry
{
public:
	/**
	 * The theme a widget should use. Never null. Order: a theme override on the widget or an ancestor, the theme of
	 * the widget's local player, the game instance's active theme, the project default, the built-in theme.
	 */
	static UPrismTheme* ResolveTheme(const UWidget* Widget);

	/** The theme used where there is no game instance: the designer, editor previews, widgets without a world. */
	static UPrismTheme* GetDefaultTheme();

#if WITH_EDITOR
	/**
	 * Gives a Widget Blueprint a theme of its own in the designer: asked with the outermost user widget of a widget that is
	 * in no game, before the project's default theme. Null means none. The editor module sets it.
	 */
	using FFindPreviewTheme = TFunction<UPrismTheme*(const UUserWidget& Root)>;
	static void SetPreviewThemeFinder(FFindPreviewTheme Finder);

	/** Every theme asset of the project and its plugins, whether the settings name it or not. Loads them. */
	static TArray<const UPrismTheme*> LoadAllThemes();
#endif

	static void Register(UWidget* Widget);
	static void Unregister(UWidget* Widget);

	/** Calls HandleThemeChanged on every registered widget. Cheap enough for a theme switch, not for every frame. */
	static void BroadcastThemeChanged();

	/**
	 * Calls HandleThemeChanged on the registered widgets at or inside Root only: for a theme override set on Root, which
	 * changes nothing outside it. Popups that belong to a widget inside Root (GetThemeParent) are inside too.
	 */
	static void BroadcastThemeChanged(const UWidget* Root);

	/** The next widget up when looking for a theme: the popup's owner, the panel parent, or the user widget around a root. */
	static const UWidget* GetThemeParent(const UWidget* Widget);

	static int32 GetNumRegisteredWidgets();
};

/**
 * Registers a widget with the theme registry for as long as it has Slate resources.
 * Call Bind from RebuildWidget (or OnWidgetRebuilt) and Unbind from ReleaseSlateResources.
 */
struct PRISMUI_API FPrismThemeBinding
{
	~FPrismThemeBinding();

	void Bind(UWidget* Widget);
	void Unbind();

	/**
	 * Call from SynchronizeProperties with the widget's theme override. The designer's Details panel writes the
	 * property without calling SetThemeOverride, so a change seen here is told to every themed widget and the widgets
	 * inside follow it. The first call after Bind only records the override: the widgets inside were built with it.
	 * Only the bound widget and what is inside it are told.
	 */
	void SyncThemeOverride(const UPrismTheme* ThemeOverride);

private:
	TWeakObjectPtr<UWidget> BoundWidget;
	TWeakObjectPtr<const UPrismTheme> SyncedOverride;
	bool bOverrideSynced = false;
};
