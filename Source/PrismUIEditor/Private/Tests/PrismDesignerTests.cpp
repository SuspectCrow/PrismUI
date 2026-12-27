// What Prism changes in the UMG designer, in a real Widget Blueprint editor: Duplicate and Paste, and the slot's padding row.

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Editor.h"
#include "Framework/Commands/GenericCommands.h"
#include "Framework/Commands/UICommandList.h"
#include "HAL/PlatformApplicationMisc.h"
#include "IDetailTreeNode.h"
#include "IPropertyRowGenerator.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Layout/PrismSides.h"
#include "Misc/AutomationTest.h"
#include "Misc/FeedbackContext.h"
#include "Misc/NotifyHook.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UObject/Package.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintEditor.h"
#include "WidgetBlueprintFactory.h"
#include "Widgets/PrismShape.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace PrismDesignerTestsPrivate
{
	UWidgetBlueprint* MakeBlueprint(const TCHAR* Name)
	{
		UPackage* Package = CreatePackage(*FString::Printf(TEXT("/Temp/PrismDesigner/%s"), Name));
		UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
		Factory->ParentClass = UUserWidget::StaticClass();
		return Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(UWidgetBlueprint::StaticClass(), Package, Name, RF_Public | RF_Standalone | RF_Transactional, nullptr, GWarn));
	}

	FWidgetBlueprintEditor* Open(UAssetEditorSubsystem& Editors, UWidgetBlueprint* Blueprint)
	{
		FKismetEditorUtilities::CompileBlueprint(Blueprint);
		Editors.OpenEditorForAsset(Blueprint);
		return static_cast<FWidgetBlueprintEditor*>(Editors.FindEditorForAsset(Blueprint, false));
	}

	void Close(UAssetEditorSubsystem& Editors, UWidgetBlueprint* Blueprint)
	{
		Editors.CloseAllEditorsForAsset(Blueprint);
		Blueprint->ClearFlags(RF_Public | RF_Standalone);
		Blueprint->GetPackage()->SetDirtyFlag(false);
	}

	/** Copies what a row writes from the preview to the Blueprint, as the designer's Details panel does. */
	struct FDesignerHook : public FNotifyHook
	{
		explicit FDesignerHook(FWidgetBlueprintEditor& InEditor) : Editor(InEditor) {}

		virtual void NotifyPreChange(FEditPropertyChain* Property) override { Editor.MigrateFromChain(nullptr, Property, true); }
		virtual void NotifyPostChange(const FPropertyChangedEvent& Event, FEditPropertyChain* Property) override
		{
			if (Event.ChangeType != EPropertyChangeType::Interactive)
			{
				Editor.MigrateFromChain(&Event, Property, false);
			}
		}

		FWidgetBlueprintEditor& Editor;
	};

	TSharedPtr<IPropertyHandle> FindSlotPadding(const TArray<TSharedRef<IDetailTreeNode>>& Nodes)
	{
		for (const TSharedRef<IDetailTreeNode>& Node : Nodes)
		{
			const TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
			const FProperty* Property = Handle.IsValid() ? Handle->GetProperty() : nullptr;
			if (Property && Property->GetFName() == TEXT("Padding") && Property->GetOwnerStruct() == UOverlaySlot::StaticClass())
			{
				return Handle;
			}
			TArray<TSharedRef<IDetailTreeNode>> Children;
			Node->GetChildren(Children);
			if (const TSharedPtr<IPropertyHandle> Found = FindSlotPadding(Children))
			{
				return Found;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismDesignerCopyTest, "PrismUI.Editor.DesignerCopy",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismDesignerCopyTest::RunTest(const FString& Parameters)
{
	UAssetEditorSubsystem* Editors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
	UWidgetBlueprint* Blueprint = PrismDesignerTestsPrivate::MakeBlueprint(TEXT("WBP_Copy"));
	if (!TestTrue(TEXT("An editor and a Widget Blueprint"), Editors && Blueprint))
	{
		return false;
	}
	UCanvasPanel* Canvas = Blueprint->WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	Blueprint->WidgetTree->RootWidget = Canvas;
	const auto Add = [Blueprint, Canvas](UClass* Class, const TCHAR* Name, const FAnchors& Anchors, const FMargin& Offsets)
	{
		UWidget* Widget = Blueprint->WidgetTree->ConstructWidget<UWidget>(Class, Name);
		UCanvasPanelSlot* Slot = Canvas->AddChildToCanvas(Widget);
		Slot->SetAnchors(Anchors);
		Slot->SetOffsets(Offsets);
		return Widget;
	};
	const FMargin PlainOffsets(320.f, 180.f, 200.f, 100.f);
	const FMargin StretchedOffsets(40.f, 60.f, 80.f, 50.f);
	UWidget* Plain = Add(UPrismShape::StaticClass(), TEXT("Plain"), FAnchors(0.f, 0.f), PlainOffsets);
	UWidget* Stretched = Add(UPrismShape::StaticClass(), TEXT("Stretched"), FAnchors(0.f, 0.f, 1.f, 0.f), StretchedOffsets);
	UWidget* Engine = Add(UImage::StaticClass(), TEXT("Engine"), FAnchors(0.f, 0.f), PlainOffsets);

	FWidgetBlueprintEditor* Editor = PrismDesignerTestsPrivate::Open(*Editors, Blueprint);
	if (!TestTrue(TEXT("The editor opens"), Editor && Editor->DesignerCommandList.IsValid()))
	{
		return false;
	}

	/** Runs a command with one widget selected. Gives the slot of the one new widget. */
	const auto Run = [&](UWidget* Widget, const TSharedPtr<FUICommandInfo>& Command) -> UCanvasPanelSlot*
	{
		const TArray<UWidget*> Before = Canvas->GetAllChildren();
		Editor->SelectWidgets({ Editor->GetReferenceFromTemplate(Widget) }, false);
		if (const FUIAction* Action = Editor->DesignerCommandList->GetActionForCommand(Command))
		{
			Action->Execute();
		}
		TArray<UWidget*> Added = Canvas->GetAllChildren();
		Added.RemoveAll([&Before](UWidget* Child) { return Before.Contains(Child); });
		return Added.Num() == 1 ? Cast<UCanvasPanelSlot>(Added[0]->Slot) : nullptr;
	};
	const auto IsAt = [Editor](const UCanvasPanelSlot* Slot, const FMargin& Offsets)
	{
		const UWidget* Preview = Slot ? Editor->GetReferenceFromTemplate(Slot->Content).GetPreview() : nullptr;
		const UCanvasPanelSlot* Shown = Preview ? Cast<UCanvasPanelSlot>(Preview->Slot) : nullptr;
		return Shown && Slot->GetPosition().Equals(FVector2D(Offsets.Left, Offsets.Top), 0.5) && Shown->GetPosition().Equals(Slot->GetPosition(), 0.5);
	};

	const int32 Count = Canvas->GetChildrenCount();
	const UCanvasPanelSlot* Copy = Run(Plain, FGenericCommands::Get().Duplicate);
	TestTrue(*FString::Printf(TEXT("A duplicate lands on the original: %s"), Copy ? *Copy->GetPosition().ToString() : TEXT("none")), IsAt(Copy, PlainOffsets));
	TestTrue(TEXT("...in its size"), Copy && Copy->GetSize().Equals(FVector2D(PlainOffsets.Right, PlainOffsets.Bottom), 0.5));
	GEditor->UndoTransaction();
	TestEqual(TEXT("One undo takes it away"), Canvas->GetChildrenCount(), Count);

	Copy = Run(Stretched, FGenericCommands::Get().Duplicate);
	TestTrue(*FString::Printf(TEXT("A stretched one too: %s %s"), Copy ? *Copy->GetPosition().ToString() : TEXT("none"), Copy ? *Copy->GetSize().ToString() : TEXT("")),
		IsAt(Copy, StretchedOffsets) && Copy->GetSize().Equals(FVector2D(StretchedOffsets.Right, StretchedOffsets.Bottom), 0.5));

	FString Clipboard;
	FPlatformApplicationMisc::ClipboardPaste(Clipboard);
	Run(Plain, FGenericCommands::Get().Copy);
	Copy = Run(Plain, FGenericCommands::Get().Paste);
	TestTrue(*FString::Printf(TEXT("A pasted one too: %s"), Copy ? *Copy->GetPosition().ToString() : TEXT("none")), IsAt(Copy, PlainOffsets));
	FPlatformApplicationMisc::ClipboardCopy(*Clipboard);

	Copy = Run(Engine, FGenericCommands::Get().Duplicate);
	TestTrue(TEXT("The engine's widgets are left to the engine"), Copy && Copy->GetPosition().IsNearlyZero());

	PrismDesignerTestsPrivate::Close(*Editors, Blueprint);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPrismSlotPaddingTest, "PrismUI.Editor.SlotPadding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FPrismSlotPaddingTest::RunTest(const FString& Parameters)
{
	using namespace PrismDesignerTestsPrivate;
	UAssetEditorSubsystem* Editors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
	UWidgetBlueprint* Blueprint = MakeBlueprint(TEXT("WBP_SlotPadding"));
	if (!TestTrue(TEXT("An editor and a Widget Blueprint"), Editors && Blueprint))
	{
		return false;
	}
	UOverlay* Overlay = Blueprint->WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	Blueprint->WidgetTree->RootWidget = Overlay;
	UPrismShape* Shape = Blueprint->WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Shape"));
	const UOverlaySlot* Slot = Overlay->AddChildToOverlay(Shape);

	FWidgetBlueprintEditor* Editor = Open(*Editors, Blueprint);
	const FWidgetReference Reference = Editor ? Editor->GetReferenceFromTemplate(Shape) : FWidgetReference();
	const UOverlaySlot* Shown = Reference.GetPreview() ? Cast<UOverlaySlot>(Reference.GetPreview()->Slot) : nullptr;
	if (TestTrue(TEXT("The designer shows the shape"), Shown != nullptr))
	{
		Editor->SelectWidgets({ Reference }, false);
		FDesignerHook Hook(*Editor);
		FPropertyRowGeneratorArgs Args;
		Args.NotifyHook = &Hook;
		const TSharedRef<IPropertyRowGenerator> Generator = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor")).CreatePropertyRowGenerator(Args);
		Generator->SetObjects({ Reference.GetPreview() });
		const TSharedPtr<IPropertyHandle> Padding = FindSlotPadding(Generator->GetRootTreeNodes());
		const TSharedPtr<FPrismSides> Sides = Padding.IsValid() ? FPrismSides::Make(Padding.ToSharedRef()) : nullptr;
		if (TestTrue(TEXT("Its slot has a padding to edit"), Sides.IsValid()))
		{
			TestFalse(TEXT("...without a token"), Sides->CanHaveToken(PrismSideMask::All));
			for (const TSharedRef<IPropertyHandle>& Side : Sides->GetValueHandles(PrismSideMask::Horizontal))
			{
				Side->SetValue(24.f);
			}
			const FMargin Wanted(24.f, 0.f);
			TestTrue(TEXT("Left and right are on the designer's widget"), Shown->GetPadding() == Wanted);
			TestTrue(TEXT("...and in the Blueprint"), Slot->GetPadding() == Wanted);
		}
	}
	Close(*Editors, Blueprint);
	return true;
}

#endif
