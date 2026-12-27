#include "AssetDefinitionRegistry.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Core/PrismUISettings.h"
#include "Editor.h"
#include "Editor/Transactor.h"
#include "Engine/Texture2D.h"
#include "Gradient/PrismGradientModel.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientPresetAsset.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Misc/AutomationTest.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PrismTextureBaker.h"
#include "PropertyHandle.h"
#include "Rendering/PrismShapeDesc.h"
#include "ScopedTransaction.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismStyleAsset.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismGradientAssetTests
{
	const TCHAR* TempFolder = TEXT("/Temp/PrismGradientPresetTests");
	/** Save as Preset and Bake to Texture need a writable folder; what they make there is never saved and is removed. */
	const TCHAR* WritableFolder = TEXT("/Game/PrismUITests/Gradient");

	TArray<FPrismGradientStop> BlackToWhite()
	{
		return { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Black)), FPrismGradientStop(1.f, FPrismColor(FLinearColor::White)) };
	}

	TArray<FPrismGradientStop> RedGreenBlue()
	{
		return { FPrismGradientStop(0.f, FPrismColor(FLinearColor::Red)), FPrismGradientStop(0.4f, FPrismColor(FLinearColor::Green)),
			FPrismGradientStop(1.f, FPrismColor(FLinearColor::Blue)) };
	}

	UPrismShapeStyle* MakeStyle()
	{
		UPrismShapeStyle* Style = NewObject<UPrismShapeStyle>(CreatePackage(TempFolder), NAME_None, RF_Transactional);
		FPrismFill Fill;
		Fill.Type = EPrismFillType::LinearGradient;
		Fill.Stops = BlackToWhite();
		Style->Appearance.Fills = { Fill };
		return Style;
	}

	/** The first fill in the Details tree. */
	TSharedPtr<IPropertyHandle> FindFill(const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			const FStructProperty* Struct = Handle.IsValid() && Handle->IsValidHandle() ? CastField<FStructProperty>(Handle->GetProperty()) : nullptr;
			if (Struct && Struct->Struct == FPrismFill::StaticStruct())
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children, true);
			if (const TSharedPtr<IPropertyHandle> Found = FindFill(Children))
			{
				return Found;
			}
		}
		return nullptr;
	}

	bool UndoNamed(FAutomationTestBase& Test, const FString& Title)
	{
		const FString Last = GEditor->Trans->GetUndoContext(false).Title.ToString();
		return Test.TestEqual(TEXT("The last undo step is the edit"), Last, Title) && GEditor->UndoTransaction();
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientSessionPresetTest, "PrismUI.Gradient.SessionPreset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientSessionPresetTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientAssetTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	UPrismShapeStyle* Style = MakeStyle();
	FPrismFill& StyleFill = Style->Appearance.Fills[0];
	UPrismGradientPreset* Preset = NewObject<UPrismGradientPreset>(CreatePackage(TempFolder), NAME_None, RF_Transactional);
	Preset->Stops = RedGreenBlue();
	Preset->bBlendLikeFigma = false;

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style });
	const TSharedPtr<IPropertyHandle> Fill = FindFill(Generator->GetRootTreeNodes());
	if (!TestTrue(TEXT("Details has the fill"), Fill.IsValid()))
	{
		return false;
	}
	const TSharedPtr<IPropertyHandle> PresetHandle = Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset));
	const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)), PresetHandle);
	Session->Attach();
	TestTrue(TEXT("Without a preset: the fill's own stops, editable"), Session->CanEdit() && Session->GetPreset() == nullptr
		&& FPrismGradientModel::SameStops(Session->GetStops(), BlackToWhite()));

	// Picked as the picker does: the preset's colours show, read only.
	{
		FScopedTransaction Transaction(INVTEXT("Pick Test Preset"));
		UObject* const Value = Preset;
		PresetHandle->SetValue(Value);
	}
	Session->Refresh();
	TestTrue(TEXT("With a preset: its stops are shown"), Session->GetPreset() == Preset && FPrismGradientModel::SameStops(Session->GetStops(), RedGreenBlue()));
	TestFalse(TEXT("...read only"), Session->CanEdit());
	Session->AddStop();
	TestEqual(TEXT("Add Stop changes neither the fill's own stops"), StyleFill.Stops.Num(), 2);
	TestEqual(TEXT("...nor the preset's"), Preset->Stops.Num(), 3);

	// An edit in the preset's own asset shows here.
	Preset->Modify();
	Preset->Stops[1].Position = 0.6f;
	FPropertyChangedEvent Event(FindFProperty<FProperty>(UPrismGradientPreset::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, Stops)));
	Preset->PostEditChangeProperty(Event);
	TestEqual(TEXT("The preset's edit reaches the session"), Session->GetStops()[1].Position, 0.6f);

	// Detach: the colours and the blend become the fill's own, one undo step.
	Session->DetachPreset();
	TestNull(TEXT("Detach clears the preset"), StyleFill.Preset.Get());
	TestTrue(TEXT("...the fill has the preset's stops"), FPrismGradientModel::SameStops(StyleFill.Stops, Preset->Stops));
	TestFalse(TEXT("...and its blend"), StyleFill.bBlendLikeFigma);
	TestTrue(TEXT("...and the session can edit them"), Session->CanEdit());
	TestEqual(TEXT("The preset is not changed"), Preset->Stops.Num(), 3);
	if (UndoNamed(*this, TEXT("Detach Gradient Preset")))
	{
		TestTrue(TEXT("Undo: the preset again"), StyleFill.Preset.Get() == Preset && Session->GetPreset() == Preset);
		TestTrue(TEXT("Undo: the fill's own stops and blend again"), FPrismGradientModel::SameStops(StyleFill.Stops, BlackToWhite()) && StyleFill.bBlendLikeFigma);
	}

	// Save as Preset: a new asset with these colours, used at once.
	UndoNamed(*this, TEXT("Pick Test Preset"));
	Session->Refresh();
	if (!TestTrue(TEXT("Back to the fill's own stops"), Session->CanEdit()))
	{
		return false;
	}
	const FString AssetName = FString::Printf(TEXT("UI_TestGradient_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPrismGradientPreset* Saved = Session->SaveAsPreset(WritableFolder, AssetName);
	if (!TestNotNull(TEXT("Save as Preset makes the asset"), Saved))
	{
		return false;
	}
	TestEqual(TEXT("...with the name asked for"), Saved->GetName(), AssetName);
	TestTrue(TEXT("...these stops and this blend"), FPrismGradientModel::SameStops(Saved->Stops, BlackToWhite()) && Saved->bBlendLikeFigma);
	TestTrue(TEXT("...and the fill uses it"), StyleFill.Preset.Get() == Saved && Session->GetPreset() == Saved);
	if (UndoNamed(*this, TEXT("Save Gradient as Preset")))
	{
		TestNull(TEXT("Undo: the fill no longer uses it"), StyleFill.Preset.Get());
	}

	// The asset was never saved: take it out of the registry and memory.
	FAssetRegistryModule::AssetDeleted(Saved);
	Saved->ClearFlags(RF_Public | RF_Standalone);
	Saved->GetPackage()->SetDirtyFlag(false);
	Saved->MarkAsGarbage();
	Saved->GetOutermost()->MarkAsGarbage();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientSessionTokenTest, "PrismUI.Gradient.SessionToken",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientSessionTokenTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientAssetTests;
	if (!TestNotNull(TEXT("The editor is running"), GEditor) || !TestNotNull(TEXT("The editor has an undo buffer"), GEditor->Trans.Get()))
	{
		return false;
	}
	const FName Token(TEXT("Gradient.Test"));
	TStrongObjectPtr<UPrismGradientPreset> Named(NewObject<UPrismGradientPreset>(CreatePackage(TempFolder), NAME_None, RF_Transactional));
	Named->Stops = RedGreenBlue();
	TStrongObjectPtr<UPrismTheme> Theme(NewObject<UPrismTheme>(CreatePackage(TempFolder), NAME_None, RF_Transactional));
	Theme->Parent = UPrismTheme::GetBuiltInTheme();
	Theme->Gradients.Add(Token, Named.Get());
	UPrismUISettings* Settings = GetMutableDefault<UPrismUISettings>();
	const TGuardValue<TSoftObjectPtr<UPrismTheme>> DefaultTheme(Settings->DefaultTheme, Theme.Get());

	UPrismShapeStyle* Style = MakeStyle();
	FPrismFill& StyleFill = Style->Appearance.Fills[0];
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style });
	const TSharedPtr<IPropertyHandle> Fill = FindFill(Generator->GetRootTreeNodes());
	if (!TestTrue(TEXT("Details has the fill"), Fill.IsValid()))
	{
		return false;
	}
	const TSharedPtr<IPropertyHandle> TokenHandle = Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, GradientToken));
	const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)),
		Fill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)), TokenHandle);
	Session->Attach();

	{
		FScopedTransaction Transaction(INVTEXT("Pick Test Token"));
		TokenHandle->SetValue(Token);
	}
	Session->Refresh();
	TestTrue(TEXT("With a token: the theme's gradient is shown"), Session->GetThemeGradient() == Token && Session->GetPreset() == Named.Get()
		&& FPrismGradientModel::SameStops(Session->GetStops(), RedGreenBlue()));
	TestFalse(TEXT("...read only"), Session->CanEdit());

	// The theme takes the name away: what the fill has of its own is back, and can be edited.
	FPropertyChangedEvent Event(FindFProperty<FProperty>(UPrismTheme::StaticClass(), GET_MEMBER_NAME_CHECKED(UPrismTheme, Gradients)));
	Theme->Gradients.Remove(Token);
	Theme->PostEditChangeProperty(Event);
	TestTrue(TEXT("A theme without the token: the fill's own stops, editable"), Session->CanEdit() && Session->GetThemeGradient().IsNone()
		&& FPrismGradientModel::SameStops(Session->GetStops(), BlackToWhite()));
	Theme->Gradients.Add(Token, Named.Get());
	Theme->PostEditChangeProperty(Event);
	TestFalse(TEXT("The theme's edit reaches the session"), Session->CanEdit());

	Session->DetachPreset();
	TestTrue(TEXT("Detach clears the token"), StyleFill.GradientToken.IsNone());
	TestTrue(TEXT("...and the fill has the colours"), FPrismGradientModel::SameStops(StyleFill.Stops, RedGreenBlue()) && Session->CanEdit());
	if (UndoNamed(*this, TEXT("Detach Gradient Preset")))
	{
		TestTrue(TEXT("Undo: the token and the fill's own stops again"), StyleFill.GradientToken == Token
			&& FPrismGradientModel::SameStops(StyleFill.Stops, BlackToWhite()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientPresetAssetTest, "PrismUI.Gradient.PresetAsset",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientPresetAssetTest::RunTest(const FString& Parameters)
{
	// The Add menu lists it under Prism UI, and the Content Browser names it.
	const UPrismGradientPresetFactory* Factory = GetDefault<UPrismGradientPresetFactory>();
	TestTrue(TEXT("The factory makes presets from the Add menu"), Factory->SupportedClass == UPrismGradientPreset::StaticClass() && Factory->CanCreateNew()
		&& Factory->ShouldShowInNewMenu());
	TestEqual(TEXT("New presets start with the UI_ prefix"), Factory->GetDefaultNewAssetName().Left(3), FString(TEXT("UI_")));
	const UAssetDefinition* Definition = UAssetDefinitionRegistry::Get()->GetAssetDefinitionForClass(UPrismGradientPreset::StaticClass());
	if (!TestNotNull(TEXT("The preset has its asset definition"), Definition))
	{
		return false;
	}
	TestTrue(TEXT("...which is ours"), Definition->IsA<UPrismGradientPresetAssetDefinition>());
	const TConstArrayView<FAssetCategoryPath> Categories = Definition->GetAssetCategories();
	TestTrue(TEXT("...in the Prism UI category"), Categories.Num() == 1 && Categories[0].GetCategoryText().ToString() == TEXT("Prism UI"));

	// Its Details: the stops are the strip, the blend keeps its row.
	UPrismGradientPreset* Preset = NewObject<UPrismGradientPreset>(CreatePackage(PrismGradientAssetTests::TempFolder), NAME_None, RF_Transactional);
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Preset });
	bool bStopsArray = false;
	bool bBlendRow = false;
	TFunction<void(const TArray<TSharedRef<IDetailTreeNode>>&)> Visit = [&](const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->IsValidHandle())
			{
				const FName Name = Handle->GetProperty()->GetFName();
				// The array as an array has children: one per stop. The strip row has none.
				TArray<TSharedRef<IDetailTreeNode>> Children;
				Node->GetChildren(Children, true);
				bStopsArray |= Name == GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, Stops) && Children.Num() > 0;
				bBlendRow |= Name == GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, bBlendLikeFigma);
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children, true);
			Visit(Children);
		}
	};
	Visit(Generator->GetRootTreeNodes());
	TestFalse(TEXT("The stops are not listed one by one: the strip shows them"), bStopsArray);
	TestTrue(TEXT("Blend like Figma keeps its row"), bBlendRow);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismGradientBakeTest, "PrismUI.Gradient.Bake",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FPrismGradientBakeTest::RunTest(const FString& Parameters)
{
	using namespace PrismGradientAssetTests;
	constexpr int32 Small = 8;
	const auto Pixel = [](const TArray<FColor>& Pixels, int32 X, int32 Y) { return Pixels[Y * Small + X]; };

	// The pixels follow the gradient's type and angle, as a shape of that size draws it.
	FPrismGradient Gradient;
	FPrismPaint Paint;
	TArray<FColor> Pixels;
	Gradient.Angle = 90.f;
	Gradient.Resolve(nullptr, Paint);
	PrismTextureBaker::BakeGradientPixels(Paint, Small, Pixels);
	TestTrue(TEXT("90 degrees: dark on the left, light on the right"), Pixel(Pixels, 0, 0).R < Pixel(Pixels, Small - 1, 0).R);
	TestTrue(TEXT("...the same down each column"), Pixel(Pixels, 2, 0) == Pixel(Pixels, 2, Small - 1));
	Gradient.Angle = 180.f;
	Gradient.Resolve(nullptr, Paint);
	PrismTextureBaker::BakeGradientPixels(Paint, Small, Pixels);
	TestTrue(TEXT("180 degrees: dark at the top, light at the bottom"), Pixel(Pixels, 0, 0).R < Pixel(Pixels, 0, Small - 1).R);
	TestTrue(TEXT("...the same along each row"), Pixel(Pixels, 0, 2) == Pixel(Pixels, Small - 1, 2));
	Gradient.Type = EPrismGradientType::Radial;
	Gradient.Resolve(nullptr, Paint);
	PrismTextureBaker::BakeGradientPixels(Paint, Small, Pixels);
	TestTrue(TEXT("Radial: dark in the middle, light in the corners"), Pixel(Pixels, Small / 2, Small / 2).R < Pixel(Pixels, 0, 0).R);

	// From the window: the fill as drawn, into a new texture beside the edited asset.
	UPrismShapeStyle* Style = NewObject<UPrismShapeStyle>(CreatePackage(*(FString(WritableFolder) / TEXT("UI_BakeTest"))), TEXT("UI_BakeTest"), RF_Transactional);
	FPrismFill Fill;
	Fill.Type = EPrismFillType::LinearGradient;
	// Not 90: a preset's own stops run at 90 degrees, and this must be the fill's angle.
	Fill.Angle = 180.f;
	Fill.Stops = RedGreenBlue();
	Style->Appearance.Fills = { Fill };
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	const TSharedRef<IPropertyRowGenerator> Generator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({ Style });
	const TSharedPtr<IPropertyHandle> FillHandle = FindFill(Generator->GetRootTreeNodes());
	if (!TestTrue(TEXT("Details has the fill"), FillHandle.IsValid()))
	{
		return false;
	}
	const TSharedRef<FPrismGradientEditSession> Session = MakeShared<FPrismGradientEditSession>(
		FillHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(),
		FillHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, bBlendLikeFigma)),
		FillHandle->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Preset)));
	Session->Attach();
	FPrismPaint SessionPaint;
	if (!TestTrue(TEXT("The session gives the fill's paint"), Session->MakePaint(SessionPaint)))
	{
		return false;
	}
	TestTrue(TEXT("...its type and angle"), SessionPaint.Type == EPrismFillType::LinearGradient && SessionPaint.AngleDegrees == 180.f);

	constexpr int32 Size = 16;
	UTexture2D* Texture = Session->BakeToTexture(Size);
	if (TestNotNull(TEXT("Bake to Texture makes a texture"), Texture))
	{
		TestEqual(TEXT("Named after the asset, without its prefix"), Texture->GetName(), FString::Printf(TEXT("T_BakeTest_Gradient_%d"), Size));
		TestTrue(TEXT("In the asset's folder"), Texture->GetPathName().StartsWith(FString(WritableFolder) + TEXT("/")));
		TestTrue(TEXT("Size x Size, sRGB, clamped"), Texture->Source.GetSizeX() == Size && Texture->Source.GetSizeY() == Size && Texture->SRGB
			&& Texture->AddressX == TA_Clamp && Texture->AddressY == TA_Clamp);
		TArray<FColor> Expected;
		PrismTextureBaker::BakeGradientPixels(SessionPaint, Size, Expected);
		TArray64<uint8> Data;
		TestTrue(TEXT("Its pixels are the gradient's"), Texture->Source.GetMipData(Data, 0) && Data.Num() == Expected.Num() * Expected.GetTypeSize()
			&& FMemory::Memcmp(Data.GetData(), Expected.GetData(), Data.Num()) == 0);
		FAssetRegistryModule::AssetDeleted(Texture);
		Texture->ClearFlags(RF_Public | RF_Standalone);
		Texture->MarkAsGarbage();
		Texture->GetOutermost()->MarkAsGarbage();
	}

	// A preset's own stops have no shape: left to right, beside the preset.
	UPrismGradientPreset* Preset = NewObject<UPrismGradientPreset>(CreatePackage(*(FString(WritableFolder) / TEXT("UI_Sunset"))), TEXT("UI_Sunset"), RF_Transactional);
	TSharedPtr<IPropertyHandle> PresetStops;
	TSharedPtr<IPropertyHandle> PresetBlend;
	const TSharedRef<IPropertyRowGenerator> PresetGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	PresetGenerator->SetObjects({ Preset });
	TFunction<void(const TArray<TSharedRef<IDetailTreeNode>>&)> Visit = [&](const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			if (Handle.IsValid() && Handle->IsValidHandle())
			{
				const FName Name = Handle->GetProperty()->GetFName();
				PresetStops = Name == GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, Stops) ? Handle : PresetStops;
				PresetBlend = Name == GET_MEMBER_NAME_CHECKED(UPrismGradientPreset, bBlendLikeFigma) ? Handle : PresetBlend;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children, true);
			Visit(Children);
		}
	};
	Visit(PresetGenerator->GetRootTreeNodes());
	if (TestTrue(TEXT("The preset's Details has its stops"), PresetStops.IsValid()))
	{
		const TSharedRef<FPrismGradientEditSession> PresetSession = MakeShared<FPrismGradientEditSession>(PresetStops.ToSharedRef(), PresetBlend);
		PresetSession->Attach();
		FPrismPaint PresetPaint;
		TestTrue(TEXT("A preset bakes left to right"), PresetSession->MakePaint(PresetPaint) && PresetPaint.Type == EPrismFillType::LinearGradient
			&& PresetPaint.AngleDegrees == 90.f && PresetPaint.Stops.Num() == Preset->Stops.Num());
		FString Folder;
		FString BaseName;
		PresetSession->GetBakeTarget(Folder, BaseName);
		TestEqual(TEXT("...beside the preset"), Folder, FString(WritableFolder));
		TestEqual(TEXT("...named after it without UI_"), BaseName, FString(TEXT("Sunset")));
	}

	// Something in no asset at all bakes into /Game.
	const TSharedRef<IPropertyRowGenerator> LooseGenerator = PropertyEditor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	UPrismShapeStyle* Loose = NewObject<UPrismShapeStyle>(GetTransientPackage());
	Loose->Appearance.Fills = { Fill };
	LooseGenerator->SetObjects({ Loose });
	if (const TSharedPtr<IPropertyHandle> LooseFill = FindFill(LooseGenerator->GetRootTreeNodes()))
	{
		const TSharedRef<FPrismGradientEditSession> LooseSession = MakeShared<FPrismGradientEditSession>(
			LooseFill->GetChildHandle(GET_MEMBER_NAME_CHECKED(FPrismFill, Stops)).ToSharedRef(), nullptr);
		FString Folder;
		FString BaseName;
		LooseSession->GetBakeTarget(Folder, BaseName);
		TestEqual(TEXT("No asset: the /Game folder"), Folder, FString(TEXT("/Game")));
	}

	for (UObject* Made : { static_cast<UObject*>(Style), static_cast<UObject*>(Preset) })
	{
		Made->GetOutermost()->SetDirtyFlag(false);
		Made->MarkAsGarbage();
		Made->GetOutermost()->MarkAsGarbage();
	}
	return true;
}

#endif
