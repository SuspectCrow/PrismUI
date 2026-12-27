#include "PrismDefaultContent.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "CommonButtonBase.h"
#include "Components/ContentWidget.h"
#include "Editor.h"
#include "Engine/World.h"
#include "UMGEditorModule.h"
#include "UObject/Package.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"

DEFINE_LOG_CATEGORY_STATIC(LogPrismDefaultContent, Log, All);

namespace PrismDefaultContentPrivate
{
	FDelegateHandle CreatedHandle;

	/** On the UCLASS of a widget outside Prism UI that builds its layout as Prism UI's own do (PrismNativeTree). */
	const FName ReadyLayoutKey(TEXT("PrismReadyLayout"));

	bool HasReadyLayout(const UClass* Class)
	{
		return Class && Class->HasAnyClassFlags(CLASS_Native) && !Class->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated)
			&& Class->IsChildOf(UUserWidget::StaticClass())
			&& (Class->GetOutermost()->GetName() == TEXT("/Script/PrismUI") || Class->HasMetaData(ReadyLayoutKey));
	}

	/** Drops an object out of the asset, into the transient package. */
	void Discard(UObject* Object)
	{
		Object->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty);
	}

	/** The moved parts become part of the asset: saved, and undoable like widgets added by hand. */
	void MakePersistent(UObject* Object, const UObject* BuiltBy)
	{
		TArray<UObject*> Objects;
		GetObjectsWithOuter(Object, Objects, EGetObjectsFlags::IncludeNestedObjects);
		Objects.Add(Object);
		for (UObject* Each : Objects)
		{
			Each->ClearFlags(RF_Transient);
			Each->SetFlags(RF_Transactional);
			// Events a part bound to the throwaway widget that built it would point out of the asset.
			for (TFieldIterator<FMulticastDelegateProperty> It(Each->GetClass()); It; ++It)
			{
				if (const FMulticastScriptDelegate* Delegate = It->GetMulticastDelegate(It->ContainerPtrToValuePtr<void>(Each)))
				{
					const_cast<FMulticastScriptDelegate*>(Delegate)->RemoveAll(BuiltBy);
				}
			}
			// Single-cast ones too (a Menu Anchor's Get Menu Content): saved, they would point at an object outside.
			for (TFieldIterator<FDelegateProperty> It(Each->GetClass()); It; ++It)
			{
				FScriptDelegate* Delegate = It->GetPropertyValuePtr_InContainer(Each);
				if (Delegate && Delegate->GetUObject() == BuiltBy)
				{
					Delegate->Unbind();
				}
			}
		}
	}

	void HandleCreated(IUMGEditorModule::FWidgetBlueprintCreatedArgs Args)
	{
		if (Args.Blueprint)
		{
			PrismDefaultContent::Fill(*Args.Blueprint, Args.ParentClass);
		}
	}
}

void PrismDefaultContent::Register()
{
	using namespace PrismDefaultContentPrivate;
	IUMGEditorModule& UMGEditor = FModuleManager::LoadModuleChecked<IUMGEditorModule>(TEXT("UMGEditor"));
	CreatedHandle = UMGEditor.OnWidgetBlueprintCreated().AddStatic(&HandleCreated);
}

void PrismDefaultContent::Unregister()
{
	using namespace PrismDefaultContentPrivate;
	if (IUMGEditorModule* UMGEditor = FModuleManager::GetModulePtr<IUMGEditorModule>(TEXT("UMGEditor")))
	{
		UMGEditor->OnWidgetBlueprintCreated().Remove(CreatedHandle);
	}
	CreatedHandle.Reset();
}

bool PrismDefaultContent::Fill(UWidgetBlueprint& Blueprint, UClass* ParentClass)
{
	using namespace PrismDefaultContentPrivate;

	UWidgetTree* Into = Blueprint.WidgetTree;
	if (!HasReadyLayout(ParentClass) || !Into)
	{
		return false;
	}
	// Only a new, empty Blueprint: nothing but the root panel the engine's factory may have added.
	TArray<UWidget*> Existing;
	Into->GetAllWidgets(Existing);
	UWidget* FactoryRoot = Into->RootWidget;
	if (Existing.Num() > 1 || (FactoryRoot && !(FactoryRoot->IsA<UPanelWidget>() && Cast<UPanelWidget>(FactoryRoot)->GetChildrenCount() == 0)))
	{
		return false;
	}

	// The class builds its layout when a widget of it initializes; a throwaway one builds it, and its parts move here.
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UUserWidget* Builder = World ? CreateWidget<UUserWidget>(World, ParentClass) : nullptr;
	if (!Builder || !Builder->WidgetTree)
	{
		return false;
	}
	// Applies the look the class gives its own parts (colours, typography, spacing), so the copy starts with it.
	Builder->SynchronizeProperties();

	UWidgetTree* From = Builder->WidgetTree;
	UWidget* Root = From->RootWidget;
	// CommonUI wraps a button's content in an internal button at run time; a Blueprint keeps only the content.
	if (UCommonButtonInternalBase* Internal = Cast<UCommonButtonInternalBase>(Root))
	{
		Root = Internal->GetContent();
		if (Root)
		{
			Root->RemoveFromParent();
		}
		Discard(Internal);
	}
	if (!Root)
	{
		return false;
	}

	if (FactoryRoot)
	{
		Into->RootWidget = nullptr;
		Blueprint.OnVariableRemoved(FactoryRoot->GetFName());
		Discard(FactoryRoot);
	}

	TArray<UObject*> Parts;
	GetObjectsWithOuter(From, Parts, EGetObjectsFlags::None);
	for (UObject* Part : Parts)
	{
		Part->Rename(*Part->GetName(), Into, REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty);
		MakePersistent(Part, Builder);
	}
	From->RootWidget = nullptr;
	Into->RootWidget = Root;

	TArray<UWidget*> Added;
	Into->GetAllWidgets(Added);
	for (const UWidget* Widget : Added)
	{
		Blueprint.OnVariableAdded(Widget->GetFName());
	}
	Builder->MarkAsGarbage();
	UE_LOG(LogPrismDefaultContent, Log, TEXT("[DefaultContent] Fill Blueprint=%s Parent=%s Widgets=%d"), *Blueprint.GetName(), *ParentClass->GetName(), Added.Num());
	return true;
}
