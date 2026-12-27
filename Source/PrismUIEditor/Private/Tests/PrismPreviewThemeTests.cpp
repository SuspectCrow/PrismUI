#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Editor.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "Misc/FeedbackContext.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "PrismPreviewTheme.h"
#include "ToolMenus.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismText.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismPreviewThemeTestsPrivate
{
	UWidgetBlueprint* MakeBlueprint(const TCHAR* Name, UClass* Inside)
	{
		UPackage* Package = CreatePackage(*(FString(TEXT("/Temp/PrismPreviewTheme/")) + Name));
		UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
		Factory->ParentClass = UUserWidget::StaticClass();
		UWidgetBlueprint* Blueprint = Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, Name, RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
		if (Blueprint)
		{
			UVerticalBox* Root = Blueprint->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Root"));
			Blueprint->WidgetTree->RootWidget = Root;
			Root->AddChildToVerticalBox(Blueprint->WidgetTree->ConstructWidget<UWidget>(Inside, TEXT("Inside")));
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
		}
		return Blueprint;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPreviewThemeTest, "PrismUI.Editor.PreviewTheme",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismPreviewThemeTest::RunTest(const FString& Parameters)
{
	using namespace PrismPreviewThemeTestsPrivate;

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UWidgetBlueprint* Inner = MakeBlueprint(TEXT("WBP_Inner"), UPrismText::StaticClass());
	UWidgetBlueprint* Outer = Inner ? MakeBlueprint(TEXT("WBP_Outer"), Inner->GeneratedClass) : nullptr;
	if (!TestTrue(TEXT("A world and two Blueprints, one inside the other"), World && Inner && Outer))
	{
		return false;
	}
	UPackage* ThemePackage = CreatePackage(TEXT("/Temp/PrismPreviewTheme/DA_Themes"));
	const TStrongObjectPtr<UPrismTheme> Light(NewObject<UPrismTheme>(ThemePackage, TEXT("Light"), RF_Public));
	const TStrongObjectPtr<UPrismTheme> Dark(NewObject<UPrismTheme>(ThemePackage, TEXT("Dark"), RF_Public));

	const TStrongObjectPtr<UUserWidget> Preview(CreateWidget<UUserWidget>(World, TSubclassOf<UUserWidget>(Outer->GeneratedClass.Get())));
	const UUserWidget* Nested = Cast<UUserWidget>(Preview->GetWidgetFromName(TEXT("Inside")));
	const UWidget* Text = Nested ? Nested->GetWidgetFromName(TEXT("Inside")) : nullptr;
	if (!TestNotNull(TEXT("The text inside both"), Text))
	{
		return false;
	}
	const UPrismTheme* Default = FPrismThemeRegistry::GetDefaultTheme();
	TestTrue(TEXT("Nothing chosen: the project's theme"), FPrismThemeRegistry::ResolveTheme(Text) == Default && !PrismPreviewTheme::Get(*Outer));
	Outer->GetPackage()->SetDirtyFlag(false);
	PrismPreviewTheme::Set(*Outer, Light.Get());
	TestTrue(TEXT("The chosen theme"), FPrismThemeRegistry::ResolveTheme(Text) == Light.Get());
	TestTrue(TEXT("...which is a change to save"), Outer->GetPackage()->IsDirty());
	PrismPreviewTheme::Set(*Inner, Dark.Get());
	TestTrue(TEXT("Inside another the outer one's counts"), FPrismThemeRegistry::ResolveTheme(Text) == Light.Get());
	PrismPreviewTheme::Set(*Outer, nullptr);
	TestTrue(TEXT("Back to the project's"), FPrismThemeRegistry::ResolveTheme(Text) == Default);

	// The engine's name for the toolbar: another one in a later engine would leave the choice out without a word.
	TestTrue(TEXT("The designer's toolbar has the choice"), [&]()
	{
		UToolMenu* Toolbar = UToolMenus::Get()->FindMenu(TEXT("AssetEditor.WidgetBlueprintEditor.ToolBar.DesignerName"));
		FToolMenuSection* Section = Toolbar ? Toolbar->FindSection(TEXT("PrismUI")) : nullptr;
		return Section && Section->FindEntry(TEXT("PrismPreviewTheme"));
	}());

	for (UWidgetBlueprint* Blueprint : { Inner, Outer })
	{
		PrismPreviewTheme::Set(*Blueprint, nullptr);
		Blueprint->ClearFlags(RF_Public | RF_Standalone);
		Blueprint->GetPackage()->SetDirtyFlag(false);
		Blueprint->MarkAsGarbage();
	}
	return true;
}

#endif
