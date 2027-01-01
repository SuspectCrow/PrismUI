#include "Themes/PrismTokenAssetBox.h"

#include "PropertyCustomizationHelpers.h"
#include "Themes/PrismThemeTokens.h"

TSharedRef<SWidget> PrismTokenAssetBox::Make(const FPrismTokenTable& Table, TAttribute<FString> Path, TFunction<void(const FSoftObjectPath&)> Set, const UClass* Class)
{
	return SNew(SObjectPropertyEntryBox)
		.AllowedClass(Class ? Class : Table.AssetClass)
		.OnShouldFilterAsset_Lambda([Kind = &Table](const FAssetData& Asset) { return Kind->IsIcon() && !Kind->CanHold(Asset); })
		.ObjectPath(MoveTemp(Path))
		.OnObjectChanged_Lambda([Set = MoveTemp(Set)](const FAssetData& Asset) { Set(Asset.ToSoftObjectPath()); })
		.AllowClear(true)
		.DisplayThumbnail(false)
		.DisplayCompactSize(true)
		.DisplayBrowse(false)
		.DisplayUseSelected(false);
}
