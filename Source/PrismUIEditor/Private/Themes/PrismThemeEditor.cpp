#include "Themes/PrismThemeEditor.h"

#include "Core/PrismTheme.h"
#include "PrismEditorStyle.h"
#include "PropertyEditorDelegates.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Themes/SPrismTokenEditor.h"
#include "UObject/Package.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismThemeEditorPrivate
{
	const FName TokensTab(TEXT("PrismTheme_Tokens"));
}

void FPrismThemeEditor::Open(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, UPrismTheme& Theme)
{
	const TSharedRef<FPrismThemeEditor> Editor = MakeShared<FPrismThemeEditor>();
	Editor->Model = MakeShared<FPrismTokenEditorModel>(Theme);
	Editor->Init(Mode, Host, { &Theme });
}

TSharedRef<FTabManager::FLayout> FPrismThemeEditor::MakeLayout() const
{
	return FTabManager::NewLayout("PrismThemeEditor_v1")
		->AddArea
		(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Vertical)
			->Split
			(
				FTabManager::NewStack()
				->AddTab(PrismThemeEditorPrivate::TokensTab, ETabState::OpenedTab)
				->AddTab(DetailsTab, ETabState::OpenedTab)
				->SetForegroundTab(PrismThemeEditorPrivate::TokensTab)
			)
		);
}

void FPrismThemeEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FPrismAssetEditor::RegisterTabSpawners(InTabManager);
	InTabManager->RegisterTabSpawner(PrismThemeEditorPrivate::TokensTab, FOnSpawnTab::CreateSPLambda(this, [this](const FSpawnTabArgs&)
	{
		return SNew(SDockTab)
			.Label(LOCTEXT("TokensTab", "Token Editor"))
			[
				SNew(SPrismTokenEditor, Model.ToSharedRef())
			];
	}))
	.SetDisplayName(LOCTEXT("TokensTab", "Token Editor"))
	.SetGroup(MenuCategory.ToSharedRef())
	.SetIcon(PrismEditorStyle::GetIcon(PrismEditorStyle::Token));
}

void FPrismThemeEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FPrismAssetEditor::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(PrismThemeEditorPrivate::TokensTab);
}

bool FPrismThemeEditor::ShowsProperty(const FPropertyAndParent& Row) const
{
	return !PrismThemeTokens::IsTokenMap(Row.Property);
}

FName FPrismThemeEditor::GetToolkitFName() const
{
	return TEXT("PrismThemeEditor");
}

FText FPrismThemeEditor::GetBaseToolkitName() const
{
	return LOCTEXT("ToolkitName", "Token Editor");
}

FText FPrismThemeEditor::GetTabSuffix() const
{
	TArray<UObject*> Objects;
	GetSaveableObjects(Objects);
	const bool bUnsaved = Objects.ContainsByPredicate([](const UObject* Object) { return Object->GetPackage()->IsDirty(); });
	return bUnsaved ? INVTEXT("*") : FText::GetEmpty();
}

void FPrismThemeEditor::GetSaveableObjects(TArray<UObject*>& Objects) const
{
	Model->GetSaveable(Objects);
}

#undef LOCTEXT_NAMESPACE
