#pragma once

#include "CoreMinimal.h"
#include "Toolkits/AssetEditorToolkit.h"

class IDetailsView;
struct FPropertyAndParent;

/**
 * The window of a Prism asset: its Details, as in the engine's own window for data assets, with a button for each section.
 * (The engine's has no way to turn the buttons on.)
 */
class FPrismAssetEditor : public FAssetEditorToolkit
{
public:
	static void Open(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, const TArray<UObject*>& Objects);
	virtual ~FPrismAssetEditor() override;

	//~ Begin FAssetEditorToolkit
	virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager) override;
	virtual FName GetToolkitFName() const override;
	virtual FText GetBaseToolkitName() const override;
	virtual FText GetToolkitName() const override;
	virtual FText GetToolkitToolTipText() const override;
	virtual FString GetWorldCentricTabPrefix() const override;
	virtual FLinearColor GetWorldCentricTabColorScale() const override;
	//~ End FAssetEditorToolkit

protected:
	void Init(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, const TArray<UObject*>& Objects);
	virtual TSharedRef<FTabManager::FLayout> MakeLayout() const;
	virtual bool HasSectionButtons() const { return true; }
	/** Whether the Details have a row for it. */
	virtual bool ShowsProperty(const FPropertyAndParent& Row) const { return true; }

	static const FName DetailsTab;
	TSharedPtr<FWorkspaceItem> MenuCategory;

private:
	void OnObjectsReplaced(const TMap<UObject*, UObject*>& Replaced);

	TSharedPtr<IDetailsView> DetailsView;
};
