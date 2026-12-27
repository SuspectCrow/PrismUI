#include "PrismPreviewTheme.h"

#include "AssetRegistry/AssetData.h"
#include "Blueprint/UserWidget.h"
#include "ContentBrowserModule.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Blueprint.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "IContentBrowserSingleton.h"
#include "Modules/ModuleManager.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintEditor.h"
#include "WidgetBlueprintToolMenuContext.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "PrismUIEditor"

namespace PrismPreviewThemePrivate
{
	/** The name in the asset's metadata: saved with the asset, left out of a cooked game. */
	const TCHAR* const MetadataName = TEXT("PrismPreviewTheme");

	/** The engine's name for the toolbar of a Widget Blueprint's Designer tab. */
	const TCHAR* const DesignerToolbar = TEXT("AssetEditor.WidgetBlueprintEditor.ToolBar.DesignerName");

	constexpr float PickerWidth = 320.f;
	constexpr float PickerHeight = 360.f;

	TWeakObjectPtr<const UPrismTheme> ForAll;

	UPrismTheme* FindForWidget(const UUserWidget& Root)
	{
		if (const UPrismTheme* Theme = ForAll.Get())
		{
			return const_cast<UPrismTheme*>(Theme);
		}
		// The class of a preview is the Blueprint's own; a widget inside one is shown with the theme of the outermost.
		const UBlueprint* Blueprint = Cast<UBlueprint>(Root.GetClass()->ClassGeneratedBy);
		return Blueprint ? PrismPreviewTheme::Get(*Blueprint) : nullptr;
	}

	TSharedRef<SWidget> MakeMenu(TWeakObjectPtr<UBlueprint> WeakBlueprint)
	{
		const UBlueprint* Blueprint = WeakBlueprint.Get();
		const UPrismTheme* Current = Blueprint ? PrismPreviewTheme::Get(*Blueprint) : nullptr;

		FAssetPickerConfig Picker;
		Picker.Filter.ClassPaths.Add(UPrismTheme::StaticClass()->GetClassPathName());
		Picker.Filter.bRecursiveClasses = true;
		Picker.InitialAssetSelection = FAssetData(Current);
		Picker.InitialAssetViewType = EAssetViewType::List;
		Picker.bAllowNullSelection = false;
		Picker.SelectionMode = ESelectionMode::Single;
		Picker.OnAssetSelected.BindLambda([WeakBlueprint](const FAssetData& Asset)
		{
			UBlueprint* Chosen = WeakBlueprint.Get();
			const UPrismTheme* Theme = Cast<UPrismTheme>(Asset.GetAsset());
			if (Chosen && Theme && Theme != PrismPreviewTheme::Get(*Chosen))
			{
				PrismPreviewTheme::Set(*Chosen, Theme);
				FSlateApplication::Get().DismissAllMenus();
			}
		});

		FMenuBuilder Menu(/*bInShouldCloseWindowAfterMenuSelection*/ true, nullptr);
		Menu.BeginSection(NAME_None, LOCTEXT("PreviewThemeSection", "Theme of this Widget Blueprint in the designer"));
		Menu.AddMenuEntry(
			LOCTEXT("PreviewThemeDefault", "Project default"),
			LOCTEXT("PreviewThemeDefaultTooltip", "The Default Theme of Project Settings > Prism UI."),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateLambda([WeakBlueprint]()
				{
					if (UBlueprint* Chosen = WeakBlueprint.Get())
					{
						PrismPreviewTheme::Set(*Chosen, nullptr);
					}
				}),
				FCanExecuteAction(),
				FIsActionChecked::CreateLambda([bDefault = Current == nullptr]() { return bDefault; })),
			NAME_None,
			EUserInterfaceActionType::RadioButton);
		const FContentBrowserModule& ContentBrowser = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser"));
		Menu.AddWidget(
			SNew(SBox).WidthOverride(PickerWidth).HeightOverride(PickerHeight)[ContentBrowser.Get().CreateAssetPicker(Picker)],
			FText::GetEmpty(), /*bNoIndent*/ true);
		Menu.EndSection();
		return Menu.MakeWidget();
	}

	void AddToToolbar(FToolMenuSection& Section)
	{
		const UWidgetBlueprintToolMenuContext* Context = Section.FindContext<UWidgetBlueprintToolMenuContext>();
		const TSharedPtr<FWidgetBlueprintEditor> Editor = Context ? Context->WidgetBlueprintEditor.Pin() : nullptr;
		const TWeakObjectPtr<UBlueprint> Blueprint = Editor ? Cast<UBlueprint>(Editor->GetWidgetBlueprintObj()) : nullptr;
		if (!Blueprint.IsValid())
		{
			return;
		}
		Section.AddEntry(FToolMenuEntry::InitComboButton(
			TEXT("PrismPreviewTheme"),
			FUIAction(),
			FOnGetContent::CreateStatic(&MakeMenu, Blueprint),
			TAttribute<FText>::CreateLambda([Blueprint]()
			{
				const UBlueprint* Shown = Blueprint.Get();
				const UPrismTheme* Theme = Shown ? PrismPreviewTheme::Get(*Shown) : nullptr;
				return Theme ? FText::Format(LOCTEXT("PreviewThemeNamed", "Theme: {0}"), FText::FromString(Theme->GetName())) : LOCTEXT("PreviewThemeNone", "Theme: Default");
			}),
			LOCTEXT("PreviewThemeTooltip", "The Prism theme the designer shows this Widget Blueprint with. It is saved with the asset and changes nothing in the game."),
			FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("ClassIcon.WidgetBlueprint"))));
	}
}

UPrismTheme* PrismPreviewTheme::Get(const UBlueprint& Blueprint)
{
	const FString* Path = Blueprint.GetPackage()->GetMetaData().FindValue(&Blueprint, PrismPreviewThemePrivate::MetadataName);
	if (!Path || Path->IsEmpty())
	{
		return nullptr;
	}
	const TSoftObjectPtr<UPrismTheme> Theme{FSoftObjectPath(*Path)};
	if (UPrismTheme* Loaded = Theme.Get())
	{
		return Loaded;
	}
	return IsInGameThread() && !IsGarbageCollecting() && !UE::IsSavingPackage() ? Theme.LoadSynchronous() : nullptr;
}

void PrismPreviewTheme::Set(UBlueprint& Blueprint, const UPrismTheme* Theme)
{
	FMetaData& Metadata = Blueprint.GetPackage()->GetMetaData();
	if (Theme)
	{
		Metadata.SetValue(&Blueprint, PrismPreviewThemePrivate::MetadataName, *Theme->GetPathName());
	}
	else
	{
		Metadata.RemoveValue(&Blueprint, PrismPreviewThemePrivate::MetadataName);
	}
	Blueprint.MarkPackageDirty();
	FPrismThemeRegistry::BroadcastThemeChanged();
}

void PrismPreviewTheme::SetForAll(const UPrismTheme* Theme)
{
	PrismPreviewThemePrivate::ForAll = Theme;
	FPrismThemeRegistry::BroadcastThemeChanged();
}

const UPrismTheme* PrismPreviewTheme::GetForAll()
{
	return PrismPreviewThemePrivate::ForAll.Get();
}

void PrismPreviewTheme::Startup()
{
	FPrismThemeRegistry::SetPreviewThemeFinder(&PrismPreviewThemePrivate::FindForWidget);
}

void PrismPreviewTheme::Shutdown()
{
	FPrismThemeRegistry::SetPreviewThemeFinder(nullptr);
}

void PrismPreviewTheme::RegisterMenu()
{
	UToolMenu* Toolbar = UToolMenus::Get()->ExtendMenu(PrismPreviewThemePrivate::DesignerToolbar);
	FToolMenuSection& Section = Toolbar->FindOrAddSection(TEXT("PrismUI"));
	Section.AddDynamicEntry(TEXT("PrismPreviewTheme"), FNewToolMenuSectionDelegate::CreateStatic(&PrismPreviewThemePrivate::AddToToolbar));
}

#undef LOCTEXT_NAMESPACE
