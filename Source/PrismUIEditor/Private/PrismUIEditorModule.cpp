#include "ContentBrowserMenuContexts.h"
#include "Core/PrismTypes.h"
#include "Core/PrismUISettings.h"
#include "Customizations/PrismButtonDetails.h"
#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismListViewDetails.h"
#include "Customizations/PrismRichTextDetails.h"
#include "Customizations/PrismScreenStackDetails.h"
#include "Customizations/PrismScrollBoxDetails.h"
#include "Customizations/PrismSections.h"
#include "Customizations/PrismTextDetails.h"
#include "Gradient/PrismGradientCustomization.h"
#include "Gradient/PrismGradientDesigner.h"
#include "Gradient/PrismGradientPresetAsset.h"
#include "Layers/PrismLayerCustomizations.h"
#include "Layout/PrismLayoutCustomizations.h"
#include "Materials/MaterialInterface.h"
#include "Modules/ModuleInterface.h"
#include "Modules/ModuleManager.h"
#include "PrismCookRules.h"
#include "PrismDefaultContent.h"
#include "PrismDesignerCopy.h"
#include "PrismEditorStyle.h"
#include "PrismPlaySwitches.h"
#include "PrismPaletteIcons.h"
#include "PrismPreviewTheme.h"
#include "PropertyEditorModule.h"
#include "PrismTextureBaker.h"
#include "States/PrismLookCustomizations.h"
#include "Styles/PrismGradientPreset.h"
#include "Styling/AppStyle.h"
#include "ThumbnailRendering/ThumbnailManager.h"
#include "Themes/PrismThemeStatusBar.h"
#include "Tokens/PrismTokenCustomizations.h"
#include "ToolMenus.h"
#include "Widgets/PrismButtonBase.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismRichText.h"
#include "Widgets/PrismScreenStack.h"
#include "Widgets/PrismScrollBox.h"
#include "Widgets/PrismText.h"
#include "Widgets/PrismTileView.h"
#include "UObject/ICookInfo.h"

#define LOCTEXT_NAMESPACE "PrismUIEditor"

/** Editor-only tools of Prism UI. Nothing here ships with the game. */
class FPrismUIEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPrismUIEditorModule::RegisterMenus));
		ModifyCookHandle = UE::Cook::FDelegates::ModifyCook.AddRaw(this, &FPrismUIEditorModule::ModifyCook);
		PlaySwitches.Bind();
		PrismPreviewTheme::Startup();
		PrismDesignerCopy::Startup();

		PrismEditorStyle::Startup();
		FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(PropertyEditorName);
		PropertyEditor.RegisterCustomPropertyTypeLayout(FPrismGradient::StaticStruct()->GetFName(),
			FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FPrismGradientCustomization::MakeInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismGradientPreset::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismGradientPresetCustomization::MakeInstance));
		// The engine properties Prism overrides; Blueprint subclasses are covered too.
		PropertyEditor.RegisterCustomClassLayout(UPrismText::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismTextDetails::MakeInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismButtonBase::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismButtonDetails::MakeInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismRichText::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismRichTextDetails::MakeInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismScrollBox::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismScrollBoxDetails::MakeInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismListView::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismListViewDetails::MakeListInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismTileView::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismListViewDetails::MakeTileInstance));
		PropertyEditor.RegisterCustomClassLayout(UPrismScreenStack::StaticClass()->GetFName(),
			FOnGetDetailCustomizationInstance::CreateStatic(&FPrismScreenStackDetails::MakeInstance));
		PrismTokenCustomizations::Register(PropertyEditor);
		PrismLayoutCustomizations::Register(PropertyEditor);
		PrismLayerCustomizations::Register(PropertyEditor);
		PrismLookCustomizations::Register(PropertyEditor);
		PrismDetailsMark::Register(PropertyEditor);
		PrismSections::Register(PropertyEditor);
		PropertyEditor.NotifyCustomizationModuleChanged();
		UThumbnailManager::Get().RegisterCustomRenderer(UPrismGradientPreset::StaticClass(), UPrismGradientPresetThumbnailRenderer::StaticClass());
		PrismDefaultContent::Register();
		PrismGradientDesigner::Startup();
		PrismPaletteIcons::Startup();
	}

	virtual void ShutdownModule() override
	{
		PrismPaletteIcons::Shutdown();
		PrismGradientDesigner::Shutdown();
		PrismDefaultContent::Unregister();
		if (UObjectInitialized())
		{
			UThumbnailManager::Get().UnregisterCustomRenderer(UPrismGradientPreset::StaticClass());
		}
		if (FPropertyEditorModule* PropertyEditor = FModuleManager::GetModulePtr<FPropertyEditorModule>(PropertyEditorName))
		{
			PropertyEditor->UnregisterCustomPropertyTypeLayout(FPrismGradient::StaticStruct()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismGradientPreset::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismText::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismButtonBase::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismRichText::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismScrollBox::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismListView::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismTileView::StaticClass()->GetFName());
			PropertyEditor->UnregisterCustomClassLayout(UPrismScreenStack::StaticClass()->GetFName());
			PrismTokenCustomizations::Unregister(*PropertyEditor);
			PrismLayoutCustomizations::Unregister(*PropertyEditor);
			PrismLayerCustomizations::Unregister(*PropertyEditor);
			PrismLookCustomizations::Unregister(*PropertyEditor);
			PrismDetailsMark::Unregister(*PropertyEditor);
			PrismSections::Unregister(*PropertyEditor);
			PropertyEditor->NotifyCustomizationModuleChanged();
		}
		PrismEditorStyle::Shutdown();
		UE::Cook::FDelegates::ModifyCook.Remove(ModifyCookHandle);
		PlaySwitches.Unbind();
		PrismDesignerCopy::Shutdown();
		PrismPreviewTheme::Shutdown();
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
	}

private:
	inline static const FName PropertyEditorName = TEXT("PropertyEditor");

	FPrismPlaySwitches PlaySwitches;

	/** Adds the themes named in Project Settings and the assets the code loads by path to the cook: nothing references them. */
	void ModifyCook(UE::Cook::ICookInfo& CookInfo, TArray<UE::Cook::FPackageCookRule>& InOutRules)
	{
		const auto AddAll = [&InOutRules](const TArray<FName>& Packages, FName Instigator)
		{
			for (const FName Package : Packages)
			{
				UE::Cook::FPackageCookRule& Rule = InOutRules.AddDefaulted_GetRef();
				Rule.PackageName = Package;
				Rule.InstigatorName = Instigator;
				Rule.CookRule = UE::Cook::EPackageCookRule::AddToCook;
			}
		};
		TArray<FName> Packages;
		PrismCookRules::GatherSettingsPackages(*GetDefault<UPrismUISettings>(), Packages);
		AddAll(Packages, TEXT("PrismUI.Settings"));
		PrismCookRules::GatherBuiltInThemePackages(*GetDefault<UPrismUISettings>(), Packages);
		AddAll(Packages, TEXT("PrismUI.BuiltInTheme"));
		PrismCookRules::GatherCodePackages(Packages);
		AddAll(Packages, TEXT("PrismUI.Code"));
	}

	FDelegateHandle ModifyCookHandle;

	void RegisterMenus()
	{
		FToolMenuOwnerScoped OwnerScoped(this);
		PrismPreviewTheme::RegisterMenu();
		PrismThemeStatusBar::RegisterMenu();
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(TEXT("ContentBrowser.AssetContextMenu.MaterialInterface"));
		FToolMenuSection& Section = Menu->FindOrAddSection(TEXT("GetAssetActions"));
		Section.AddSubMenu(
			TEXT("PrismBakeTexture"),
			LOCTEXT("BakeMenu", "Bake to Prism Texture"),
			LOCTEXT("BakeMenuTooltip", "Draws each selected User Interface material once into a new texture beside it, for a pattern that never changes. The materials are not changed."),
			FNewToolMenuDelegate::CreateStatic(&FPrismUIEditorModule::MakeBakeSizeMenu),
			/*bInOpenSubMenuOnClick*/ false,
			FSlateIcon(FAppStyle::GetAppStyleSetName(), TEXT("ClassIcon.Texture2D")));
	}

	static void MakeBakeSizeMenu(UToolMenu* SubMenu)
	{
		FToolMenuSection& Section = SubMenu->AddSection(TEXT("PrismBakeSizes"));
		for (const int32 Size : PrismTextureBaker::MenuSizes)
		{
			const FText SizeText = FText::AsNumber(Size, &FNumberFormattingOptions::DefaultNoGrouping());
			Section.AddMenuEntry(
				FName(*FString::Printf(TEXT("PrismBake%d"), Size)),
				FText::Format(LOCTEXT("BakeSize", "{0} x {0}"), SizeText),
				FText::Format(LOCTEXT("BakeSizeTooltip", "Makes a new {0} x {0} texture beside each selected material. Existing textures are not replaced."), SizeText),
				FSlateIcon(),
				FToolMenuExecuteAction::CreateLambda([Size](const FToolMenuContext& MenuContext)
				{
					if (const UContentBrowserAssetContextMenuContext* Context = UContentBrowserAssetContextMenuContext::FindContextWithAssets(MenuContext))
					{
						PrismTextureBaker::BakeToTextures(Context->LoadSelectedObjects<UMaterialInterface>(), Size);
					}
				}));
		}
	}
};

IMPLEMENT_MODULE(FPrismUIEditorModule, PrismUIEditor)

#undef LOCTEXT_NAMESPACE
