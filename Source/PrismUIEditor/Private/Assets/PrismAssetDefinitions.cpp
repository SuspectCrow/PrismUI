#include "Assets/PrismAssetDefinitions.h"

#include "Assets/PrismAssetEditor.h"
#include "Core/PrismTheme.h"
#include "PrismEditorStyle.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Styles/PrismStyleAsset.h"
#include "Themes/PrismThemeEditor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismAssetDefinitions)

#define LOCTEXT_NAMESPACE "PrismAssetDefinitions"

FLinearColor UPrismAssetDefinition::GetAssetColor() const
{
	return PrismEditorStyle::PurpleLine;
}

TConstArrayView<FAssetCategoryPath> UPrismAssetDefinition::GetAssetCategories() const
{
	static const TArray<FAssetCategoryPath> Categories = { FAssetCategoryPath(LOCTEXT("PrismUICategory", "Prism UI")) };
	return Categories;
}

EAssetCommandResult UPrismAssetDefinition::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	FPrismAssetEditor::Open(EToolkitMode::Standalone, OpenArgs.ToolkitHost, OpenArgs.LoadObjects<UObject>());
	return EAssetCommandResult::Handled;
}

FText UPrismStyleAssetDefinition::GetAssetDisplayName() const
{
	return LOCTEXT("Style", "Prism Style");
}

FText UPrismStyleAssetDefinition::GetAssetDisplayName(const FAssetData& AssetData) const
{
	const UClass* Class = AssetData.GetClass();
	return Class ? Class->GetDisplayNameText() : GetAssetDisplayName();
}

TConstArrayView<FAssetCategoryPath> UPrismStyleAssetDefinition::GetAssetCategories() const
{
	static const TArray<FAssetCategoryPath> Categories = {
		FAssetCategoryPath(LOCTEXT("PrismUICategory", "Prism UI"), LOCTEXT("StyleSubCategory", "Style")) };
	return Categories;
}

TSoftClassPtr<UObject> UPrismStyleAssetDefinition::GetAssetClass() const
{
	return UPrismStyleAsset::StaticClass();
}

FText UPrismKeyGlyphsAssetDefinition::GetAssetDisplayName() const
{
	return LOCTEXT("KeyGlyphs", "Prism Key Glyphs");
}

TSoftClassPtr<UObject> UPrismKeyGlyphsAssetDefinition::GetAssetClass() const
{
	return UPrismKeyGlyphs::StaticClass();
}

FText UPrismThemeAssetDefinition::GetAssetDisplayName() const
{
	return LOCTEXT("Theme", "Prism Theme");
}

TSoftClassPtr<UObject> UPrismThemeAssetDefinition::GetAssetClass() const
{
	return UPrismTheme::StaticClass();
}

EAssetCommandResult UPrismThemeAssetDefinition::OpenAssets(const FAssetOpenArgs& OpenArgs) const
{
	// The window shows a theme beside its relatives, so each one opened gets a window of its own.
	for (UPrismTheme* Theme : OpenArgs.LoadObjects<UPrismTheme>())
	{
		FPrismThemeEditor::Open(EToolkitMode::Standalone, OpenArgs.ToolkitHost, *Theme);
	}
	return EAssetCommandResult::Handled;
}

#undef LOCTEXT_NAMESPACE
