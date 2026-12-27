// The fill window: what each kind of fill writes, how the colour area picks, and what it does with materials.

#include "AssetRegistry/AssetRegistryModule.h"
#include "Core/PrismTheme.h"
#include "Core/PrismTypes.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Engine/Texture2D.h"
#include "Fill/PrismFillEdit.h"
#include "Fill/PrismHsv.h"
#include "Fill/PrismMaterialEdit.h"
#include "Fill/PrismUIMaterials.h"
#include "Fill/SPrismColorPad.h"
#include "Fill/SPrismMaterialGallery.h"
#include "Fill/SPrismSolidPage.h"
#include "Gradient/PrismGradientEditSession.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "InputCoreTypes.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styles/PrismStyleAsset.h"
#include "Tokens/PrismTokenField.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismFillWindowTestsPrivate
{
	const TCHAR* Perlin = TEXT("/PrismUI/Materials/MI_PrismNoise_Perlin.MI_PrismNoise_Perlin");
	const TCHAR* Spots = TEXT("/PrismUI/Materials/MI_PrismNoise_Spots.MI_PrismNoise_Spots");
	const TCHAR* Stripes = TEXT("/PrismUI/Textures/T_PrismStripes.T_PrismStripes");

	/** A style with one fill and one stroke, and the fill as the window edits it. */
	struct FEditedFill
	{
		TStrongObjectPtr<UPrismShapeStyle> Style;
		TSharedPtr<IPropertyRowGenerator> Generator;
		TSharedPtr<FPrismGradientEditSession> Session;
		TSharedPtr<FPrismFillEdit> Fill;

		explicit FEditedFill(bool bStroke = false)
			: Style(NewObject<UPrismShapeStyle>(CreatePackage(TEXT("/Game/PrismUITests/Fill/UI_FillTest")), NAME_None, RF_Transactional))
		{
			Style->Appearance.Fills = { FPrismFill(FPrismColor(FLinearColor::Red)) };
			Style->Appearance.Strokes = { FPrismStroke(FPrismColor(FLinearColor::Red), 2.f) };
			Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
			Generator->SetObjects({ Style.Get() });
			const TSharedPtr<IPropertyHandle> Handle = Find(Generator->GetRootTreeNodes(), bStroke ? FPrismStroke::StaticStruct() : FPrismFill::StaticStruct());
			const TSharedPtr<IPropertyHandle> Paint = Handle.IsValid() && bStroke ? Handle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismStroke, Paint)) : Handle;
			if (Paint.IsValid())
			{
				Session = MakeShared<FPrismGradientEditSession>(Paint->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
					Paint->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)), Paint->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)),
					Paint->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken)));
				Session->Attach();
				Fill = FPrismFillEdit::Make(*Session);
			}
		}

		const FPrismFill& Get() const { return Style->Appearance.Fills[0]; }

		static TSharedPtr<IPropertyHandle> Find(const TArray<TSharedRef<IDetailTreeNode>>& Nodes, const UScriptStruct* Type)
		{
			for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
			{
				const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
				const FStructProperty* Struct = Handle.IsValid() && Handle->IsValidHandle() ? CastField<FStructProperty>(Handle->GetProperty()) : nullptr;
				if (Struct && Struct->Struct == Type)
				{
					return Handle;
				}
				TArray<TSharedRef<IDetailTreeNode>> Children;
				Node->GetChildren(Children, true);
				if (const TSharedPtr<IPropertyHandle> Found = Find(Children, Type))
				{
					return Found;
				}
			}
			return nullptr;
		}
	};

	FString GetLastEdit()
	{
		return GEditor->Trans->GetUndoContext(false).Title.ToString();
	}

	bool IsNear(const FLinearColor& A, const FLinearColor& B)
	{
		return A.Equals(B, 0.005f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismHsvTest, "PrismUI.FillWindow.Hsv", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismHsvTest::RunTest(const FString& Parameters)
{
	using namespace PrismFillWindowTestsPrivate;
	for (const FColor Color : { FColor(0x4C, 0x8D, 0xFF), FColor(0xF0, 0x50, 0x6E), FColor(12, 9, 3), FColor::White, FColor::Black, FColor::Green })
	{
		FPrismHsv Hsv;
		Hsv.Follow(FLinearColor::FromSRGBColor(Color));
		TestEqual(FString::Printf(TEXT("%s comes back as it went in"), *Color.ToHex()), Hsv.ToColor().ToFColorSRGB(), Color);
	}
	FPrismHsv Figma;
	Figma.Follow(FLinearColor::FromSRGBColor(FColor(0x80, 0x40, 0x40)));
	TestEqual(TEXT("Saturation is the sRGB one, as in Figma"), Figma.Saturation, 0.5f, 0.01f);
	TestEqual(TEXT("Value is the sRGB one"), Figma.Value, 0.5f, 0.01f);

	FPrismHsv Kept{ 0.6f, 0.7f, 1.f };
	Kept.Follow(FLinearColor::White);
	TestEqual(TEXT("White has no hue of its own: the last one stays"), Kept.Hue, 0.6f);
	Kept = { 0.6f, 0.7f, 1.f };
	Kept.Follow(FLinearColor::Black);
	TestEqual(TEXT("Black keeps the hue"), Kept.Hue, 0.6f);
	TestEqual(TEXT("...and the saturation"), Kept.Saturation, 0.7f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFillKindTest, "PrismUI.FillWindow.Kind", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismFillKindTest::RunTest(const FString& Parameters)
{
	using namespace PrismFillWindowTestsPrivate;
	const FEditedFill Scene;
	if (!TestTrue(TEXT("Details has the fill"), Scene.Fill.IsValid()))
	{
		return false;
	}
	FPrismFillEdit& Fill = *Scene.Fill;
	TestTrue(TEXT("It opens on what the fill is"), Fill.GetTab() == EPrismFillTab::Solid);

	Fill.SetTab(EPrismFillTab::Gradient);
	TestTrue(TEXT("Gradient makes a linear one"), Scene.Get().Type == EPrismFillType::LinearGradient);
	TestEqual(TEXT("...that has colours to show"), Scene.Get().Stops.Num(), 2);
	TestEqual(TEXT("It is one undo step"), GetLastEdit(), FString(TEXT("Change Fill Type")));
	GEditor->UndoTransaction();
	TestTrue(TEXT("One undo makes it a colour again"), Scene.Get().Type == EPrismFillType::Solid && Scene.Get().Stops.IsEmpty());
	TestTrue(TEXT("...and the window follows"), Fill.GetTab() == EPrismFillTab::Solid);

	Fill.SetTab(EPrismFillTab::Image);
	TestTrue(TEXT("Without an image the tab opens"), Fill.GetTab() == EPrismFillTab::Image);
	TestTrue(TEXT("...and the fill stays"), Scene.Get().Type == EPrismFillType::Solid);
	UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, Stripes);
	Fill.SetImage(Texture);
	TestTrue(TEXT("Picking one draws it"), Scene.Get().Type == EPrismFillType::Image && Scene.Get().Image.GetResourceObject() == Texture);
	TestEqual(TEXT("...in its own size"), FVector2D(Scene.Get().Image.GetImageSize()), FVector2D(Texture->GetSizeX(), Texture->GetSizeY()));

	Fill.SetTab(EPrismFillTab::Material);
	TestTrue(TEXT("A texture is no material: the tab waits for one"), Fill.GetTab() == EPrismFillTab::Material && Fill.GetImage() == Texture);
	TestEqual(TEXT("...and shows the gallery"), Scene.Session->GetView()->Page, 1);
	Fill.SetImage(LoadObject<UObject>(nullptr, Perlin));
	TestTrue(TEXT("The first noise is laid out as tiles"), Fill.GetTab() == EPrismFillTab::Material && Scene.Get().ImageFit == EPrismImageFit::Tile);
	TestEqual(TEXT("The gallery stays open to try others"), Scene.Session->GetView()->Page, 1);
	Fill.SetImageSize(FVector2D(100.0, 50.0));
	Fill.SetImage(LoadObject<UObject>(nullptr, Spots));
	TestEqual(TEXT("Another noise keeps the tile size"), FVector2D(Scene.Get().Image.GetImageSize()), FVector2D(100.0, 50.0));

	Fill.SetTab(EPrismFillTab::Solid);
	Fill.SetTab(EPrismFillTab::Material);
	TestTrue(TEXT("Back on Material the fill has its material again"), Scene.Get().Type == EPrismFillType::Image && Fill.GetMaterial() != nullptr);
	TestEqual(TEXT("...and its settings are shown"), Scene.Session->GetView()->Page, 0);

	const FEditedFill Stroke(true);
	if (TestTrue(TEXT("Details has the stroke's paint"), Stroke.Fill.IsValid()))
	{
		TestTrue(TEXT("A stroke can be a gradient"), Stroke.Fill->HasTab(EPrismFillTab::Gradient));
		TestFalse(TEXT("...but draws no image"), Stroke.Fill->HasTab(EPrismFillTab::Image) || Stroke.Fill->HasTab(EPrismFillTab::Material));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFillColorTest, "PrismUI.FillWindow.Color", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismFillColorTest::RunTest(const FString& Parameters)
{
	using namespace PrismFillWindowTestsPrivate;
	const FEditedFill Scene;
	if (!TestTrue(TEXT("Details has the fill"), Scene.Fill.IsValid()))
	{
		return false;
	}
	FPrismFillEdit& Fill = *Scene.Fill;
	const FName Primary(TEXT("Primary"));
	Fill.GetColorField()->SetToken(Primary);
	const TOptional<FLinearColor> OfTheme = Fill.GetColor();
	TestTrue(TEXT("A token's colour is the one shown"), OfTheme.IsSet() && !IsNear(*OfTheme, FLinearColor::Red));

	// A drag in the colour area, from the token's colour.
	FPrismHsv Hsv;
	Hsv.Follow(OfTheme.Get(FLinearColor::Red));
	FPrismPadArgs Pad;
	Pad.Begin = [&Fill]() { Fill.BeginColor(); };
	Pad.End = [&Fill]() { Fill.EndColor(); };
	Pad.Get = [&Hsv]() { return TOptional<FVector2f>(FVector2f(Hsv.Saturation, 1.f - Hsv.Value)); };
	Pad.Set = [&Fill, &Hsv](const FVector2f& Place)
	{
		Hsv = { Hsv.Hue, Place.X, 1.f - Place.Y };
		Fill.SetColor(Hsv.ToColor());
	};
	const TSharedRef<SPrismColorArea> Area = SNew(SPrismColorArea, [&Hsv]() -> const FPrismHsv& { return Hsv; }, Pad);
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2f(200.f, 100.f), FSlateLayoutTransform());
	const auto MakeEvent = [](const FVector2f& Point) { return FPointerEvent(0, Point, Point, TSet<FKey>({ EKeys::LeftMouseButton }), EKeys::LeftMouseButton, 0.f, FModifierKeysState()); };
	Area->OnMouseButtonDown(Geometry, MakeEvent(FVector2f(100.f, 50.f)));
	Area->OnMouseMove(Geometry, MakeEvent(FVector2f(150.f, 20.f)));
	Area->OnMouseMove(Geometry, MakeEvent(FVector2f(400.f, -30.f)));
	Area->OnMouseButtonUp(Geometry, MakeEvent(FVector2f(400.f, -30.f)));
	TestTrue(TEXT("A picked colour takes the token's place"), Scene.Get().Color.Token.IsNone());
	TestTrue(TEXT("Past the corner is the corner: the full hue"), IsNear(Scene.Get().Color.Value, FPrismHsv{ Hsv.Hue, 1.f, 1.f }.ToColor()));
	TestEqual(TEXT("The drag is one undo step"), GetLastEdit(), FString(TEXT("Change Fill Color")));
	GEditor->UndoTransaction();
	TestEqual(TEXT("...and one undo gives the token back"), Scene.Get().Color.Token, Primary);
	TestTrue(TEXT("...over the colour it had"), IsNear(Scene.Get().Color.Value, FLinearColor::Red));

	// Making the page reads every colour of the theme.
	const TSharedRef<SPrismSolidPage> Page = SNew(SPrismSolidPage, Scene.Fill.ToSharedRef());
	Page->SlatePrepass(1.f);
	TestTrue(TEXT("The page has a size"), Page->GetDesiredSize().Y > 200.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFillMaterialTest, "PrismUI.FillWindow.Material", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismFillMaterialTest::RunTest(const FString& Parameters)
{
	using namespace PrismFillWindowTestsPrivate;
	TestEqual(TEXT("Prism has seven noises"), PrismUIMaterials::FindNoises().Num(), 7);
	for (const FAssetData& Asset : PrismUIMaterials::FindProjectMaterials())
	{
		const UMaterialInterface* Material = Cast<UMaterialInterface>(Asset.GetAsset());
		TestTrue(FString::Printf(TEXT("%s can be drawn on a widget"), *Asset.PackageName.ToString()), Material && Material->GetMaterial()->MaterialDomain == MD_UI);
		TestFalse(TEXT("...and is not Prism's"), Asset.PackageName.ToString().StartsWith(TEXT("/PrismUI/")));
	}

	const FEditedFill Scene;
	UMaterialInterface* Noise = LoadObject<UMaterialInterface>(nullptr, Perlin);
	if (!TestTrue(TEXT("Details has the fill"), Scene.Fill.IsValid()) || !TestNotNull(TEXT("The noise is there"), Noise))
	{
		return false;
	}
	const TSharedRef<SPrismMaterialGallery> Gallery = SNew(SPrismMaterialGallery, Scene.Fill.ToSharedRef());
	Gallery->Search(TEXT("edges worley"));
	TestEqual(TEXT("A search leaves what has every word"), Gallery->GetShown().Num(), 1);
	Gallery->Search(TEXT("perlin"));
	if (TestEqual(TEXT("One Perlin"), Gallery->GetShown().Num(), 1))
	{
		Gallery->Choose(Gallery->GetShown()[0]);
	}
	TestTrue(TEXT("A click in the gallery draws it"), Scene.Fill->GetMaterial() == Noise);
	TestTrue(TEXT("Prism's own is shared"), Scene.Fill->IsMaterialShared());

	// A copy, not the shipped asset, takes the edits.
	const TStrongObjectPtr<UMaterialInstanceConstant> Copy(NewObject<UMaterialInstanceConstant>(GetTransientPackage(), NAME_None, RF_Transactional));
	Copy->SetParentEditorOnly(Noise);
	FPrismMaterialEdit Edit(*Copy);
	TArray<FName> Groups;
	const FPrismMaterialParameter* Scale = nullptr;
	const FPrismMaterialParameter* Type = nullptr;
	for (const FPrismMaterialParameter& Parameter : Edit.GetParameters())
	{
		Groups.AddUnique(Parameter.Group);
		Scale = Parameter.Info.Name == TEXT("Scale") ? &Parameter : Scale;
		Type = Parameter.Info.Name == TEXT("Type") ? &Parameter : Type;
	}
	TestTrue(TEXT("The groups stand in their author's order"), Groups == TArray<FName>({ TEXT("Noise"), TEXT("Cells"), TEXT("Look"), TEXT("Motion"), TEXT("Position") }));
	if (!TestTrue(TEXT("The settings are found"), Scale && Type))
	{
		return false;
	}
	TestTrue(TEXT("Type is a choice by name"), Type->Choices.IsValid());
	TestTrue(TEXT("Scale has a slider"), Scale->Max > Scale->Min);
	const float Before = Edit.GetNumber(*Scale);
	Edit.Begin(*Scale);
	Edit.SetNumber(*Scale, Before + 1.f);
	Edit.SetNumber(*Scale, Before + 3.f);
	Edit.End();
	TestEqual(TEXT("The drag's last number is in the instance"), Edit.GetNumber(*Scale), Before + 3.f);
	TestEqual(TEXT("The noise it came from is as it was"), FPrismMaterialEdit(*Noise).GetNumber(*Scale), Before);
	TestEqual(TEXT("The drag is one undo step"), GetLastEdit(), FString(TEXT("Edit Material Scale")));
	GEditor->UndoTransaction();
	TestEqual(TEXT("...that one undo takes back"), Edit.GetNumber(*Scale), Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismFillOwnCopyTest, "PrismUI.FillWindow.OwnCopy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismFillOwnCopyTest::RunTest(const FString& Parameters)
{
	using namespace PrismFillWindowTestsPrivate;
	const FEditedFill Scene;
	UMaterialInterface* Noise = LoadObject<UMaterialInterface>(nullptr, Perlin);
	if (!TestTrue(TEXT("Details has the fill"), Scene.Fill.IsValid()) || !TestNotNull(TEXT("The noise is there"), Noise))
	{
		return false;
	}
	Scene.Fill->SetImage(Noise);
	Scene.Fill->SetImageSize(FVector2D(64.0, 64.0));
	UMaterialInstanceConstant* Copy = Cast<UMaterialInstanceConstant>(Scene.Fill->MakeOwnCopy());
	if (!TestNotNull(TEXT("A copy is made"), Copy))
	{
		return false;
	}
	TestTrue(TEXT("The fill draws it"), Scene.Fill->GetMaterial() == Copy);
	TestTrue(TEXT("It is an instance of the noise"), Copy->Parent == Noise);
	TestTrue(TEXT("Its name says whose and of what"), Copy->GetName().StartsWith(TEXT("MI_FillTest_Perlin")));
	TestTrue(TEXT("It is beside the edited asset"), Copy->GetPathName().StartsWith(TEXT("/Game/PrismUITests/Fill/")));
	TestEqual(TEXT("It lies on the shape as before"), FVector2D(Scene.Get().Image.GetImageSize()), FVector2D(64.0, 64.0));
	TestFalse(TEXT("It is nobody else's"), Scene.Fill->IsMaterialShared());
	// Never saved; nothing of it may stay for another test.
	Scene.Fill->SetImage(nullptr);
	FAssetRegistryModule::AssetDeleted(Copy);
	Copy->ClearFlags(RF_Public | RF_Standalone);
	Copy->GetPackage()->SetDirtyFlag(false);
	Copy->MarkAsGarbage();
	return true;
}

#endif
