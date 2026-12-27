#include "Customizations/PrismEngineProperties.h"

#include "Blueprint/UserWidget.h"
#include "Components/Widget.h"
#include "DetailLayoutBuilder.h"
#include "IDetailPropertyRow.h"
#include "IHasPropertyBindingExtensibility.h"
#include "Modules/ModuleManager.h"
#include "PropertyHandle.h"
#include "PrismTextureBaker.h"
#include "UMGEditorModule.h"
#include "WidgetBlueprint.h"

namespace PrismEnginePropertiesPrivate
{
	const FName UMGEditorName(TEXT("UMGEditor"));

	/** The first native class up from the object's: its defaults are what Prism sets. */
	const UObject* FindPrismDefaults(const UObject& Object)
	{
		const UClass* Class = Object.GetClass();
		while (Class && !Class->HasAnyClassFlags(CLASS_Native))
		{
			Class = Class->GetSuperClass();
		}
		return Class ? Class->GetDefaultObject() : nullptr;
	}

	/**
	 * The Widget Blueprint a widget belongs to: the designer's template widgets sit in its widget tree, the preview
	 * widgets the Details panel shows sit in a widget made from its class.
	 */
	const UWidgetBlueprint* FindWidgetBlueprint(const UWidget& Widget)
	{
		if (const UWidgetBlueprint* Blueprint = Widget.GetTypedOuter<UWidgetBlueprint>())
		{
			return Blueprint;
		}
		const UUserWidget* Outer = Widget.GetTypedOuter<UUserWidget>();
		return Outer ? Cast<UWidgetBlueprint>(UBlueprint::GetBlueprintFromClass(Outer->GetClass())) : nullptr;
	}

	bool AnyChanged(TConstArrayView<TWeakObjectPtr<UObject>> Objects, const FProperty& Property)
	{
		for (const TWeakObjectPtr<UObject>& Object : Objects)
		{
			if (Object.IsValid() && PrismEngineProperties::IsChangedFromPrismDefault(*Object, Property))
			{
				return true;
			}
		}
		return false;
	}
}

void PrismEngineProperties::HideWhileUnused(IDetailLayoutBuilder& DetailBuilder, const UClass* OwnerClass, FName PropertyName, FInEffect InEffect, bool bResetToPrismDefault)
{
	using namespace PrismEnginePropertiesPrivate;
	const TSharedRef<IPropertyHandle> Handle = DetailBuilder.GetProperty(PropertyName, OwnerClass);
	// The names are the engine's: a test checks them, this catches one an engine update renamed.
	if (!ensureMsgf(Handle->IsValidHandle(), TEXT("[Details] HideWhileUnused Property=%s Class=%s Result=NotFound"),
		*PropertyName.ToString(), *GetNameSafe(OwnerClass)))
	{
		return;
	}
	IDetailPropertyRow* Row = DetailBuilder.EditDefaultProperty(Handle);
	if (!Row)
	{
		return;
	}

	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	// Read every frame while the row exists: a change elsewhere (the Typography token, a binding) shows or hides it at once.
	// The handle is held, not weak: GetProperty makes a new one on every call and nothing else keeps it, so a weak one
	// was gone once this returned and a binding never showed the row. It holds its property node weakly, so no cycle.
	Row->Visibility(TAttribute<EVisibility>::CreateLambda([Objects, InEffect = MoveTemp(InEffect), Handle]()
	{
		const bool bShow = ShouldShow(Objects, InEffect, [&Handle](const UObject& Object)
		{
			return IsBound(Object, Handle);
		});
		return bShow ? EVisibility::Visible : EVisibility::Collapsed;
	}));

	if (bResetToPrismDefault)
	{
		const FProperty* Property = Handle->GetProperty();
		Row->OverrideResetToDefault(FResetToDefaultOverride::Create(
			FIsResetToDefaultVisible::CreateLambda([Objects, Property](TSharedPtr<IPropertyHandle>)
			{
				return Property && AnyChanged(Objects, *Property);
			}),
			FResetToDefaultHandler::CreateStatic(&ResetToPrismDefault)));
	}
}

bool PrismEngineProperties::ShouldShow(TConstArrayView<TWeakObjectPtr<UObject>> Objects, const FInEffect& InEffect, TFunctionRef<bool(const UObject&)> IsBound)
{
	if (Objects.IsEmpty())
	{
		return true;
	}
	for (const TWeakObjectPtr<UObject>& Object : Objects)
	{
		if (!Object.IsValid() || InEffect(*Object) || IsBound(*Object))
		{
			return true;
		}
	}
	return false;
}

bool PrismEngineProperties::IsChangedFromPrismDefault(const UObject& Object, const FProperty& Property)
{
	const UObject* Defaults = PrismEnginePropertiesPrivate::FindPrismDefaults(Object);
	return Defaults && Defaults != &Object && Object.IsA(Property.GetOwnerClass())
		&& !Property.Identical_InContainer(&Object, Defaults);
}

void PrismEngineProperties::ResetToPrismDefault(TSharedPtr<IPropertyHandle> Handle)
{
	const FProperty* Property = Handle.IsValid() ? Handle->GetProperty() : nullptr;
	if (!Property)
	{
		return;
	}
	TArray<UObject*> Objects;
	Handle->GetOuterObjects(Objects);
	TArray<FString> Values;
	for (const UObject* Object : Objects)
	{
		const UObject* Defaults = Object ? PrismEnginePropertiesPrivate::FindPrismDefaults(*Object) : nullptr;
		FString Value;
		if (Defaults)
		{
			// Always written: ExportText_* skips a value equal to its delta, and without one a zero value (false) comes out empty.
			Property->ExportTextItem_InContainer(Value, Defaults, nullptr, nullptr, PPF_None);
		}
		Values.Add(Value);
	}
	// Like a typed value: one undo step, and the designer carries it from the preview to the template.
	const FPropertyAccess::Result Result = Handle->SetPerObjectValues(Values);
	UE_LOG(LogPrismUIEditor, Log, TEXT("[Details] ResetToPrismDefault Property=%s Objects=%d Value=%s Result=%s"), *Property->GetName(), Objects.Num(),
		Values.IsEmpty() ? TEXT("") : *Values[0], Result == FPropertyAccess::Success ? TEXT("Success") : TEXT("Fail"));
}

bool PrismEngineProperties::IsBound(const UObject& Object, const TSharedRef<IPropertyHandle>& Handle)
{
	using namespace PrismEnginePropertiesPrivate;
	const UWidget* Widget = Cast<UWidget>(&Object);
	const FProperty* Property = Handle->GetProperty();
	const UWidgetBlueprint* Blueprint = Widget ? FindWidgetBlueprint(*Widget) : nullptr;
	if (!Blueprint || !Property)
	{
		return false;
	}
	const FString WidgetName = Widget->GetName();
	for (const FDelegateEditorBinding& Binding : Blueprint->Bindings)
	{
		if (Binding.ObjectName == WidgetName && Binding.PropertyName == Property->GetFName())
		{
			return true;
		}
	}
	if (IUMGEditorModule* UMGEditor = FModuleManager::GetModulePtr<IUMGEditorModule>(UMGEditorName))
	{
		for (const TSharedPtr<IPropertyBindingExtension>& Extension : UMGEditor->GetPropertyBindingExtensibilityManager()->GetExtensions())
		{
			if (Extension.IsValid() && Extension->CanExtend(Blueprint, Widget, Handle) && Extension->GetCurrentValue(Blueprint, Widget, Handle).IsSet())
			{
				return true;
			}
		}
	}
	return false;
}
