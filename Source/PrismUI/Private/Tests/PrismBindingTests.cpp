#include "Blueprint/UserWidget.h"
#include "Misc/AutomationTest.h"
#include "Tests/PrismTestCommon.h"
#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITORONLY_DATA

/**
 * A Prism widget's bound parts (BindWidget properties) must be Transient. They point into a widget tree that the
 * widget builds itself or that its Blueprint class binds by name at run time, so nothing needs them saved. Saved or
 * copied, they break assets: copying a Prism Button in the designer wrote "Label=WidgetTree.Label" into the
 * clipboard, pasting resolved it to another Blueprint's Label, and the screen could no longer be saved ("Illegal
 * reference to private object", 2026-12-13).
 */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismBindingsTransientTest, "PrismUI.Widgets.BindingsTransient", PrismTests::Flags)
bool FPrismBindingsTransientTest::RunTest(const FString& Parameters)
{
	int32 Checked = 0;
	for (TObjectIterator<UClass> It; It; ++It)
	{
		const UClass* Class = *It;
		if (!Class->IsChildOf(UUserWidget::StaticClass()) || Class->GetOutermost()->GetName() != TEXT("/Script/PrismUI"))
		{
			continue;
		}
		for (TFieldIterator<FObjectPropertyBase> PropIt(Class, EFieldIteratorFlags::ExcludeSuper); PropIt; ++PropIt)
		{
			const FObjectPropertyBase* Property = *PropIt;
			if (Property->HasMetaData(TEXT("BindWidget")) || Property->HasMetaData(TEXT("BindWidgetOptional")))
			{
				++Checked;
				TestTrue(FString::Printf(TEXT("%s.%s is Transient"), *Class->GetName(), *Property->GetName()), Property->HasAnyPropertyFlags(CPF_Transient));
				TestFalse(FString::Printf(TEXT("%s.%s is left out of copy and paste"), *Class->GetName(), *Property->GetName()), Property->ShouldPort(PPF_Copy));
			}
		}
	}
	TestTrue(TEXT("The Prism widgets' bound parts were found"), Checked >= 15);
	return true;
}

#endif
