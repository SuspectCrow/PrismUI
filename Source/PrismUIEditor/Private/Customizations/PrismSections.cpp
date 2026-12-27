#include "Customizations/PrismSections.h"

#include "Customizations/PrismDetailsMark.h"
#include "Engine/DataAsset.h"
#include "PrismEditorClasses.h"
#include "PropertyEditorModule.h"
#include "UObject/UObjectIterator.h"

namespace PrismSectionsPrivate
{
	struct FAdded
	{
		FName Class;
		FName Section;
	};
	TArray<FAdded> Added;
}

void PrismSections::Register(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismSectionsPrivate;
	for (const UClass* Class : TObjectRange<UClass>())
	{
		if (!Class->IsChildOf<UDataAsset>() || !PrismEditorClasses::IsPrism(Class))
		{
			continue;
		}
		const TArray<FPrismDetailsCategory> Categories = PrismDetailsMark::GetCategories(*Class);
		// A button beside All that shows the same rows says nothing.
		if (Categories.Num() < 2)
		{
			continue;
		}
		for (int32 Order = 0; Order < Categories.Num(); ++Order)
		{
			const FName Name = Categories[Order].Name;
			PropertyEditor.FindOrCreateSection(Class->GetFName(), Name, Categories[Order].Title, Order)->AddCategory(Name);
			Added.Add({ Class->GetFName(), Name });
		}
	}
}

void PrismSections::Unregister(FPropertyEditorModule& PropertyEditor)
{
	using namespace PrismSectionsPrivate;
	for (const FAdded& Section : Added)
	{
		PropertyEditor.RemoveSection(Section.Class, Section.Section);
	}
	Added.Reset();
}
