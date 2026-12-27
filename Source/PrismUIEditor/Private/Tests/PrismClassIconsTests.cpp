#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "AssetDefinitionRegistry.h"
#include "AssetToolsModule.h"
#include "Assets/PrismAssetFactories.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Components/Widget.h"
#include "Editor.h"
#include "Engine/DataAsset.h"
#include "Factories/Factory.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "IAssetTools.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "PrismAssetFactory.h"
#include "Core/PrismTheme.h"
#include "Styles/PrismStyleAsset.h"
#include "Styling/SlateIconFinder.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/UObjectIterator.h"
#include "WidgetBlueprint.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Text/STextBlock.h"

namespace PrismClassIconsTestsPrivate
{
	/** The classes a person can pick, of Prism UI and of Prism Settings when the project has it. */
	TArray<UClass*> GetClasses(const UClass* Base)
	{
		TArray<UClass*> Classes;
		for (UClass* Class : TObjectRange<UClass>())
		{
			const FString Package = Class->GetOutermost()->GetName();
			if (Class->IsChildOf(Base) && !Class->HasAnyClassFlags(CLASS_Abstract | CLASS_HideDropDown) && Class->IsNative()
				&& (Package == TEXT("/Script/PrismUI") || Package.StartsWith(TEXT("/Script/PrismSettings"))) && !Class->GetName().Contains(TEXT("Test")))
			{
				Classes.Add(Class);
			}
		}
		return Classes;
	}

	/** An image tells its picture only to its children. */
	class FImageReader : public SImage
	{
	public:
		static const FSlateBrush* Read(const SImage& Image)
		{
			return (Image.*(&FImageReader::GetImageAttribute))().Get();
		}
	};

	void Visit(const TSharedRef<SWidget>& Widget, TFunctionRef<void(const TSharedRef<SWidget>&)> Visitor)
	{
		Visitor(Widget);
		FChildren* Children = Widget->GetChildren();
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			Visit(Children->GetChildAt(Index), Visitor);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismClassIconsTest, "PrismUI.ClassIcons.Icons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismClassIconsTest::RunTest(const FString& Parameters)
{
	using namespace PrismClassIconsTestsPrivate;
	const TArray<UClass*> Widgets = GetClasses(UWidget::StaticClass());
	const TArray<UClass*> Assets = GetClasses(UDataAsset::StaticClass());
	TestTrue(TEXT("There are widgets and assets to look at"), Widgets.Num() > 30 && Assets.Num() > 20);
	for (UClass* Class : Widgets)
	{
		const FSlateIcon Icon = FSlateIconFinder::FindIconForClass(Class);
		TestTrue(FString::Printf(TEXT("%s has an icon of Prism's"), *Class->GetName()), Icon.GetStyleSetName().ToString().StartsWith(TEXT("Prism")));
	}
	for (UClass* Class : Assets)
	{
		// An asset's own, not its parent's: a list of styles that all look alike says nothing.
		for (const TCHAR* Kind : { TEXT("ClassIcon"), TEXT("ClassThumbnail") })
		{
			const FName Name(FString::Printf(TEXT("%s.%s"), Kind, *Class->GetName()));
			bool bFound = false;
			FSlateStyleRegistry::IterateAllStyles([&bFound, Name](const ISlateStyle& Style)
			{
				const FSlateBrush* Brush = Style.GetOptionalBrush(Name, nullptr, nullptr);
				const FString File = Brush ? Brush->GetResourceName().ToString() : FString();
				// Its large picture is a drawing of its own: the small one's lines are too thick at that size.
				bFound |= FPaths::FileExists(File) && File.Contains(TEXT("/Thumbnails/")) == Name.ToString().StartsWith(TEXT("ClassThumbnail"));
				return !bFound;
			});
			TestTrue(FString::Printf(TEXT("%s is there, and its file"), *Name.ToString()), bFound);
		}
	}
	return true;
}

/** In the palette itself: the engine gives a User Widget's children its own icon there, and rows are told by the engine's names. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismPaletteIconsTest, "PrismUI.ClassIcons.Palette",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::NonNullRHI)

bool FPrismPaletteIconsTest::RunTest(const FString& Parameters)
{
	using namespace PrismClassIconsTestsPrivate;
	constexpr int32 MaxFrames = 60;
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismClassIcons/WBP_Palette"));
	UBlueprint* Blueprint = FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), Package, TEXT("WBP_Palette"), BPTYPE_Normal,
		UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass());
	UAssetEditorSubsystem* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
	Editors->OpenEditorForAsset(Blueprint);
	IAssetEditorInstance* Editor = Editors->FindEditorForAsset(Blueprint, /*bFocusIfOpen*/ true);
	const TSharedPtr<SDockTab> Tab = Editor ? Editor->GetAssociatedTabManager()->TryInvokeTab(FName(TEXT("WidgetTemplates"))) : nullptr;
	if (TestTrue(TEXT("The palette opens"), Tab.IsValid()))
	{
		// One of a User Widget's children, and one that never was: a search leaves few enough rows to be on screen.
		for (const TCHAR* Class : { TEXT("Button"), TEXT("Badge") })
		{
			const FString Name = FString(TEXT("Prism ")) + Class;
			Visit(Tab->GetContent(), [&Name](const TSharedRef<SWidget>& Widget)
			{
				if (Widget->GetType() == TEXT("SSearchBox"))
				{
					StaticCastSharedRef<SSearchBox>(Widget)->SetText(FText::FromString(Name));
				}
			});
			bool bRight = false;
			for (int32 Frame = 0; Frame < MaxFrames && !bRight; ++Frame)
			{
				FSlateApplication::Get().Tick();
				Visit(Tab->GetContent(), [&bRight, &Name, Class](const TSharedRef<SWidget>& Widget)
				{
					if (Widget->GetType() != TEXT("SPaletteViewItem"))
					{
						return;
					}
					FString Text;
					FString Picture;
					Visit(Widget, [&Text, &Picture](const TSharedRef<SWidget>& Part)
					{
						if (Part->GetType() == TEXT("STextBlock"))
						{
							Text = StaticCastSharedRef<STextBlock>(Part)->GetText().ToString();
						}
						else if (Part->GetType() == TEXT("SImage") && Part->GetParentWidget()->GetType() == TEXT("SHorizontalBox"))
						{
							const FSlateBrush* Brush = FImageReader::Read(*StaticCastSharedRef<SImage>(Part));
							Picture = Brush ? FPaths::GetBaseFilename(Brush->GetResourceName().ToString()) : FString();
						}
					});
					bRight |= Text == Name && Picture == Class;
				});
			}
			TestTrue(Name + TEXT(" has its icon in the palette"), bRight);
		}
	}
	Editors->CloseAllEditorsForAsset(Blueprint);
	Package->SetDirtyFlag(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismAddMenuTest, "PrismUI.ClassIcons.AddMenu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismAddMenuTest::RunTest(const FString& Parameters)
{
	using namespace PrismClassIconsTestsPrivate;
	const TArray<UFactory*> Factories = FAssetToolsModule::GetModule().Get().GetNewAssetFactories();
	UPackage* Package = CreatePackage(TEXT("/Temp/PrismAddMenu"));
	TSet<FString> Names;
	for (UClass* Class : GetClasses(UDataAsset::StaticClass()))
	{
		const FString ClassName = Class->GetName();
		UFactory* const* Found = Factories.FindByPredicate([Class](const UFactory* Factory) { return Factory->GetSupportedClass() == Class; });
		if (!TestTrue(FString::Printf(TEXT("%s is in the Add menu"), *ClassName), Found != nullptr))
		{
			continue;
		}
		UFactory* Factory = *Found;
		bool bNameTaken = false;
		Names.Add(Factory->GetDisplayName().ToString(), &bNameTaken);
		TestFalse(FString::Printf(TEXT("%s has a name of its own there"), *ClassName), bNameTaken);
		const UAssetDefinition* Definition = UAssetDefinitionRegistry::Get()->GetAssetDefinitionForClass(Class);
		if (TestNotNull(FString::Printf(TEXT("%s has an asset definition"), *ClassName), Definition))
		{
			const TConstArrayView<FAssetCategoryPath> Categories = Definition->GetAssetCategories();
			TestTrue(FString::Printf(TEXT("%s is under Prism UI"), *ClassName), Categories.Num() == 1 && Categories[0].GetCategoryText().ToString() == TEXT("Prism UI"));
			TestEqual(FString::Printf(TEXT("%s is in the Style submenu if it is a widget's style"), *ClassName),
				Categories[0].HasSubCategory() && Categories[0].GetSubCategoryText().ToString() == TEXT("Style"), ClassName.EndsWith(TEXT("Style")));
		}
		const UObject* Made = Factory->FactoryCreateNew(Class, Package, *Factory->GetDefaultNewAssetName(), RF_Public | RF_Standalone, nullptr, GWarn);
		TestTrue(FString::Printf(TEXT("%s is made"), *ClassName), Made && Made->GetClass() == Class && Made->HasAnyFlags(RF_Transactional));
	}

	// The line that asks for the class: any style, one of the project's too, from beside the theme.
	UFactory* const* Any = Factories.FindByPredicate([](const UFactory* Factory) { return Factory->IsA<UPrismStyleFactory>(); });
	if (TestTrue(TEXT("Any style is in the Add menu"), Any != nullptr))
	{
		const TArray<FAssetCategoryPath> Paths = (*Any)->GetAssetMenuPathsForCategory(TEXT("Prism UI"));
		TestTrue(TEXT("Not in the Style submenu"), Paths.Num() == 1 && Paths[0].GetCategoryText().ToString() == TEXT("Prism UI") && !Paths[0].HasSubCategory());
		const FText Theme = UPrismTheme::StaticClass()->GetDisplayNameText();
		TestTrue(TEXT("Above the theme"), (*Any)->GetDisplayName().CompareToCaseIgnored(Theme) < 0);
		for (const UClass* Class : GetClasses(UPrismStyleAsset::StaticClass()))
		{
			TestTrue(FString::Printf(TEXT("%s can be picked"), *Class->GetName()), UPrismStyleFactory::CanMake(*Class));
		}
		TestFalse(TEXT("The base cannot"), UPrismStyleFactory::CanMake(*UPrismStyleAsset::StaticClass()));
		TestFalse(TEXT("Nor a theme"), UPrismStyleFactory::CanMake(*UPrismTheme::StaticClass()));

		UPrismStyleFactory* const Picked = NewObject<UPrismStyleFactory>();
		TestNull(TEXT("Nothing is made without a class"), Picked->FactoryCreateNew(Picked->GetSupportedClass(), Package, TEXT("None"), RF_Public, nullptr, GWarn));
		Picked->StyleClass = UPrismShapeStyle::StaticClass();
		TestEqual(TEXT("The name says the kind"), Picked->GetDefaultNewAssetName(), FString(TEXT("UI_ShapeStyle")));
		// The Content Browser passes the base class.
		const UObject* Made = Picked->FactoryCreateNew(Picked->GetSupportedClass(), Package, TEXT("UI_Picked"), RF_Public | RF_Standalone, nullptr, GWarn);
		TestTrue(TEXT("The picked class is made"), Made && Made->GetClass() == UPrismShapeStyle::StaticClass());
	}
	ForEachObjectWithPackage(Package, [](UObject* Object)
	{
		Object->ClearFlags(RF_Public | RF_Standalone);
		return true;
	});
	Package->SetDirtyFlag(false);
	return true;
}

#endif
