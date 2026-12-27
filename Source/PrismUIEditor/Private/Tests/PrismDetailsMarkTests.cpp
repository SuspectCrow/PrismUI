// Prism's mark in the Details panel: its categories first, the engine's below a divider.

#include "Algo/AnyOf.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Components/TextBlock.h"
#include "EdGraph/EdGraphPin.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Layout/PrismSides.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styles/PrismSelectStyle.h"
#include "UObject/Package.h"
#include "UObject/UObjectIterator.h"
#include "WidgetBlueprint.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismSelect.h"
#include "Widgets/PrismShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDetailsMarkTestsPrivate
{
	const FName Divider(TEXT("PrismUnrealDivider"));

	bool IsPrism(const UStruct* Owner)
	{
		return Owner && Owner->GetOutermost() == UPrismButton::StaticClass()->GetOutermost();
	}

	/** The properties of a category, without the members of structs. */
	void FindOwners(const TSharedRef<IDetailTreeNode>& Node, TMap<FName, const UStruct*>& Owners)
	{
		TArray<TSharedRef<IDetailTreeNode>> Children;
		Node->GetChildren(Children);
		for (const TSharedRef<IDetailTreeNode>& Child : Children)
		{
			const TSharedPtr<IPropertyHandle> Handle = Child->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->GetProperty())
			{
				Owners.Add(Handle->GetProperty()->GetFName(), Handle->GetProperty()->GetOwnerStruct());
			}
			else
			{
				FindOwners(Child, Owners);
			}
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDetailsMarkTest, "PrismUI.Details.Mark",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismDetailsMarkTest::RunTest(const FString& Parameters)
{
	using namespace PrismDetailsMarkTestsPrivate;
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const auto Generate = [&PropertyEditor](UObject* Object)
	{
		const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
		Generator->SetObjects({ Object });
		return Generator;
	};

	// Every widget of the plugin a person can place: no row lost, none on the wrong side.
	int32 Checked = 0;
	for (UClass* Class : TObjectRange<UClass>())
	{
		if (!IsPrism(Class) || !Class->IsChildOf<UWidget>() || Class->HasAnyClassFlags(CLASS_Abstract))
		{
			continue;
		}
		const TSharedRef<IPropertyRowGenerator> Generator = Generate(NewObject<UObject>(GetTransientPackage(), Class));
		bool bBelow = false;
		TMap<FName, const UStruct*> All;
		TArray<FName> Names;
		for (const TSharedRef<IDetailTreeNode>& Category : Generator->GetRootTreeNodes())
		{
			if (Category->GetNodeName() == Divider)
			{
				TestFalse(*FString::Printf(TEXT("%s has one divider"), *Class->GetName()), bBelow);
				bBelow = true;
				continue;
			}
			Names.Add(Category->GetNodeName());
			TMap<FName, const UStruct*> Owners;
			FindOwners(Category, Owners);
			for (const TPair<FName, const UStruct*>& Row : Owners)
			{
				// A member of a struct of Prism's can stand in the panel without the struct (ShowOnlyInnerProperties).
				if (IsPrism(Row.Value) == bBelow)
				{
					AddError(FString::Printf(TEXT("%s: %s in %s is on the wrong side of the divider"), *Class->GetName(), *Row.Key.ToString(), *Category->GetNodeName().ToString()));
				}
			}
			All.Append(Owners);
		}
		TestEqual(*FString::Printf(TEXT("%s: no category is there twice"), *Class->GetName()), TSet<FName>(Names).Num(), Names.Num());
		TestTrue(*FString::Printf(TEXT("%s has the divider"), *Class->GetName()), bBelow);
		for (TFieldIterator<FProperty> It(Class); It; ++It)
		{
			// A look can stand in the panel without a row of its own, under a category with its name.
			const FStructProperty* Struct = CastField<FStructProperty>(*It);
			const bool bByMembers = Struct && Algo::AnyOf(All, [Struct](const TPair<FName, const UStruct*>& Row) { return Row.Value == Struct->Struct; });
			if (IsPrism(It->GetOwnerClass()) && !bByMembers && It->HasAnyPropertyFlags(CPF_Edit) && !It->HasAnyPropertyFlags(CPF_DisableEditOnInstance)
				&& !It->HasMetaData(TEXT("EditConditionHides")) && !It->HasMetaData(TEXT("InlineEditConditionToggle"))
				&& !It->HasMetaData(TEXT("ShowOnlyInnerProperties")) && !FPrismSides::AreTokensOfMargin(**It) && !All.Contains(It->GetFName()))
			{
				AddError(FString::Printf(TEXT("%s: %s lost its row"), *Class->GetName(), *It->GetName()));
			}
		}
		++Checked;
	}
	TestTrue(TEXT("Widgets were checked"), Checked > 20);

	// What is changed the most comes first, what is rarely changed last.
	TArray<FString> Order;
	const TSharedRef<IPropertyRowGenerator> Shape = Generate(NewObject<UPrismShape>(GetTransientPackage()));
	for (const TSharedRef<IDetailTreeNode>& Category : Shape->GetRootTreeNodes())
	{
		FString Name = Category->GetNodeName().ToString();
		Name.RemoveFromStart(TEXT("Prism "));
		Order.Add(Name);
	}
	const int32 Size = Order.Find(TEXT("Size"));
	TestTrue(*FString::Printf(TEXT("Size, Content, Appearance, Theme: %s"), *FString::Join(Order, TEXT(", "))),
		Size != INDEX_NONE && Size < Order.Find(TEXT("Content")) && Order.Find(TEXT("Content")) < Order.Find(TEXT("Appearance"))
		&& Order.Find(TEXT("Appearance")) < Order.Find(TEXT("Theme")));

	// A plain engine widget and an asset that is all Prism's have nothing to tell apart.
	const auto HasDivider = [&Generate](UObject* Object)
	{
		const TSharedRef<IPropertyRowGenerator> Generator = Generate(Object);
		return Generator->GetRootTreeNodes().ContainsByPredicate([](const TSharedRef<IDetailTreeNode>& Node) { return Node->GetNodeName() == Divider; });
	};
	TestFalse(TEXT("The engine's text block has no divider"), HasDivider(NewObject<UTextBlock>(GetTransientPackage())));
	TestFalse(TEXT("A Prism style asset has none"), HasDivider(NewObject<UPrismSelectStyle>(GetTransientPackage())));

	// A game's own variables, in a category of their own and in Prism's: above the divider, none lost.
	struct FVariable
	{
		FName Name;
		const TCHAR* Category;
	};
	const FVariable Variables[] = { { TEXT("OwnSetting"), TEXT("My Game") }, { TEXT("AddedSetting"), TEXT("Prism") }, { TEXT("NestedSetting"), TEXT("Prism|Mine") } };
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismDetailsMarkTest"));
	UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(UPrismButton::StaticClass(), Package, TEXT("WBP_PrismDetailsMarkTest"), BPTYPE_Normal,
		UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass());
	const FEdGraphPinType Bool(TEXT("bool"), NAME_None, nullptr, EPinContainerType::None, false, FEdGraphTerminalType());
	for (const FVariable& Variable : Variables)
	{
		FBlueprintEditorUtils::AddMemberVariable(Blueprint, Variable.Name, Bool);
		FBlueprintEditorUtils::SetBlueprintVariableCategory(Blueprint, Variable.Name, nullptr, FText::FromString(Variable.Category));
		FBlueprintEditorUtils::SetBlueprintOnlyEditableFlag(Blueprint, Variable.Name, false);
	}
	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	const TSharedRef<IPropertyRowGenerator> Generator = Generate(NewObject<UObject>(GetTransientPackage(), Blueprint->GeneratedClass));
	TMap<FName, const UStruct*> Above;
	for (const TSharedRef<IDetailTreeNode>& Category : Generator->GetRootTreeNodes())
	{
		if (Category->GetNodeName() == Divider)
		{
			break;
		}
		FindOwners(Category, Above);
	}
	for (const FVariable& Variable : Variables)
	{
		TestTrue(*FString::Printf(TEXT("%s is above the divider"), *Variable.Name.ToString()), Above.Contains(Variable.Name));
	}
	Package->SetDirtyFlag(false);
	return true;
}

#endif
