#pragma once

#include "CoreMinimal.h"
#include "Assets/PrismAssetEditor.h"

class FPrismTokenEditorModel;
class UPrismTheme;

/**
 * The window of a theme: the Token Editor, where tokens are rows and themes are columns, and behind it the theme's
 * Details. Save writes the window's theme and the others that were changed in it.
 */
class FPrismThemeEditor : public FPrismAssetEditor
{
public:
	static void Open(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UPrismTheme& Theme);

	//~ Begin FAssetEditorToolkit
	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual FName GetToolkitFName() const override;
	virtual FText GetBaseToolkitName() const override;
	virtual FText GetTabSuffix() const override;
	virtual void GetSaveableObjects(TArray<UObject*>& Objects) const override;
	//~ End FAssetEditorToolkit

protected:
	virtual TSharedRef<FTabManager::FLayout> MakeLayout() const override;
	/** What is left is one category. */
	virtual bool HasSectionButtons() const override { return false; }
	/** Without the tokens: those are in the Token Editor. */
	virtual bool ShowsProperty(const FPropertyAndParent& Row) const override;

private:
	TSharedPtr<FPrismTokenEditorModel> Model;
};
