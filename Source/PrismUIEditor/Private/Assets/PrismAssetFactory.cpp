#include "PrismAssetFactory.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismAssetFactory)

UPrismAssetFactory::UPrismAssetFactory()
{
	bCreateNew = true;
	bEditAfterNew = true;
}

UObject* UPrismAssetFactory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	return NewObject<UObject>(InParent, Class, Name, Flags | RF_Transactional);
}

FString UPrismAssetFactory::GetDefaultNewAssetName() const
{
	return MakeAssetName(*GetSupportedClass());
}

FString UPrismAssetFactory::MakeAssetName(const UClass& Class) const
{
	FString Name = Class.GetName();
	Name.RemoveFromStart(TEXT("Prism"));
	return NamePrefix + Name;
}

FText UPrismAssetFactory::GetDisplayName() const
{
	// The styles share one asset definition, whose name is every style's.
	return GetSupportedClass()->GetDisplayNameText();
}
