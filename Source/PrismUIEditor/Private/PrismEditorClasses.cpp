#include "PrismEditorClasses.h"

#include "Core/PrismTheme.h"

bool PrismEditorClasses::IsPrism(const UStruct* Struct)
{
	return Struct && Struct->GetOutermost() == UPrismTheme::StaticClass()->GetOutermost();
}

const UClass* PrismEditorClasses::FindPrismClass(const UClass* Class)
{
	while (Class && !IsPrism(Class))
	{
		Class = Class->GetSuperClass();
	}
	return Class;
}
