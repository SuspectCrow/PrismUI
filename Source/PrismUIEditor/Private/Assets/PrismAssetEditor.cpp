#include "Assets/PrismAssetEditor.h"

#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PrismEditorStyle.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Docking/SDockTab.h"

#define LOCTEXT_NAMESPACE "PrismAssetEditor"

const FName FPrismAssetEditor::DetailsTab(TEXT("PrismAsset_Details"));

namespace PrismAssetEditorPrivate
{
	const FName AppName(TEXT("PrismAssetEditorApp"));
	/** The engine keeps the chosen section of each class under this name. */
	const FName ViewName(TEXT("PrismAssetDetails"));
}

void FPrismAssetEditor::Open(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, const TArray<UObject*>& Objects)
{
	if (!Objects.IsEmpty())
	{
		MakeShared<FPrismAssetEditor>()->Init(Mode, Host, Objects);
	}
}

FPrismAssetEditor::~FPrismAssetEditor()
{
	FCoreUObjectDelegates::OnObjectsReplaced.RemoveAll(this);
}

void FPrismAssetEditor::Init(EToolkitMode::Type Mode, const TSharedPtr<IToolkitHost>& Host, const TArray<UObject*>& Objects)
{
	FDetailsViewArgs Args;
	Args.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	Args.bShowSectionSelector = HasSectionButtons();
	Args.ViewIdentifier = PrismAssetEditorPrivate::ViewName;
	DetailsView = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreateDetailView(Args);
	FCoreUObjectDelegates::OnObjectsReplaced.AddSP(this, &FPrismAssetEditor::OnObjectsReplaced);

	InitAssetEditor(Mode, Host, PrismAssetEditorPrivate::AppName, MakeLayout(), /*bCreateDefaultStandaloneMenu*/ true, /*bCreateDefaultToolbar*/ true, Objects);
	RegenerateMenusAndToolbars();
	for (UObject* Object : Objects)
	{
		// Without it an edit cannot be undone.
		Object->SetFlags(RF_Transactional);
	}
	DetailsView->SetIsPropertyVisibleDelegate(FIsPropertyVisible::CreateLambda([Weak = TWeakPtr<FPrismAssetEditor>(SharedThis(this))](const FPropertyAndParent& Row)
	{
		const TSharedPtr<FPrismAssetEditor> Editor = Weak.Pin();
		return !Editor.IsValid() || Editor->ShowsProperty(Row);
	}));
	DetailsView->SetIsPropertyEditingEnabledDelegate(FIsPropertyEditingEnabled::CreateLambda([Weak = TWeakPtr<FPrismAssetEditor>(SharedThis(this))]()
	{
		const TSharedPtr<FPrismAssetEditor> Editor = Weak.Pin();
		return Editor.IsValid() && Editor->GetOpenMethod() == EAssetOpenMethod::Edit;
	}));
	DetailsView->SetObjects(Objects);
}

TSharedRef<FTabManager::FLayout> FPrismAssetEditor::MakeLayout() const
{
	return FTabManager::NewLayout("PrismAssetEditor_v1")
		->AddArea
		(
			FTabManager::NewPrimaryArea()
			->SetOrientation(Orient_Vertical)
			->Split(FTabManager::NewStack()->AddTab(DetailsTab, ETabState::OpenedTab))
		);
}

void FPrismAssetEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	MenuCategory = InTabManager->AddLocalWorkspaceMenuCategory(LOCTEXT("MenuCategory", "Prism UI"));
	WorkspaceMenuCategory = MenuCategory;
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);
	InTabManager->RegisterTabSpawner(DetailsTab, FOnSpawnTab::CreateSPLambda(this, [this](const FSpawnTabArgs&)
	{
		return SNew(SDockTab)
			.Label(LOCTEXT("Details", "Details"))
			[
				DetailsView.ToSharedRef()
			];
	}))
	.SetDisplayName(LOCTEXT("Details", "Details"))
	.SetGroup(MenuCategory.ToSharedRef())
	.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Details"));
}

void FPrismAssetEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
	InTabManager->UnregisterTabSpawner(DetailsTab);
}

void FPrismAssetEditor::OnObjectsReplaced(const TMap<UObject*, UObject*>& Replaced)
{
	// An asset whose class is a Blueprint gets a new object when that one compiles.
	const TArray<UObject*> Current = GetEditingObjects();
	TArray<UObject*> Objects;
	bool bChanged = false;
	for (UObject* Object : Current)
	{
		UObject* const* New = Replaced.Find(Object);
		bChanged |= New && *New;
		Objects.Add(New && *New ? *New : Object);
	}
	if (bChanged)
	{
		for (int32 Index = 0; Index < Current.Num(); ++Index)
		{
			if (Current[Index] != Objects[Index])
			{
				AddEditingObject(Objects[Index]);
				RemoveEditingObject(Current[Index]);
			}
		}
		DetailsView->SetObjects(Objects);
	}
}

FName FPrismAssetEditor::GetToolkitFName() const
{
	return TEXT("PrismAssetEditor");
}

FText FPrismAssetEditor::GetBaseToolkitName() const
{
	return LOCTEXT("ToolkitName", "Prism Asset");
}

FText FPrismAssetEditor::GetToolkitName() const
{
	const TArray<UObject*>& Objects = GetEditingObjects();
	return Objects.Num() == 1 ? GetLabelForObject(Objects[0]) : FText::Format(LOCTEXT("SeveralAssets", "{0} Prism assets"), Objects.Num());
}

FText FPrismAssetEditor::GetToolkitToolTipText() const
{
	const TArray<UObject*>& Objects = GetEditingObjects();
	return Objects.Num() == 1 ? GetToolTipTextForObject(Objects[0]) : GetToolkitName();
}

FString FPrismAssetEditor::GetWorldCentricTabPrefix() const
{
	return LOCTEXT("TabPrefix", "Prism Asset ").ToString();
}

FLinearColor FPrismAssetEditor::GetWorldCentricTabColorScale() const
{
	return PrismEditorStyle::PurpleLine;
}

#undef LOCTEXT_NAMESPACE
