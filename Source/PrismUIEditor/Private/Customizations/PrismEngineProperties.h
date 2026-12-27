#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class IDetailLayoutBuilder;
class IPropertyHandle;

/**
 * Hides the engine's own properties that a Prism widget overrides, while they have no effect, so the Details panel
 * (and its search) shows one setting for one thing. A hidden property never changes the result: a row stays visible
 * while it does something on any selected object, holds a value of its own, or is bound.
 */
namespace PrismEngineProperties
{
	/** Whether a property has an effect on this object, and so must stay visible. */
	using FInEffect = TFunction<bool(const UObject& Object)>;

	/**
	 * Hides an engine property's row while it has no effect on any selected object. A bound property always shows.
	 * OwnerClass is the class that declares the property. With bResetToPrismDefault, the row's Reset to Default puts
	 * back the value the Prism class sets, not the engine's.
	 */
	void HideWhileUnused(IDetailLayoutBuilder& DetailBuilder, const UClass* OwnerClass, FName PropertyName, FInEffect InEffect, bool bResetToPrismDefault = false);

	/** The decision without the panel, so a test can check it. Visible when an object is gone or none is given. */
	bool ShouldShow(TConstArrayView<TWeakObjectPtr<UObject>> Objects, const FInEffect& InEffect, TFunctionRef<bool(const UObject&)> IsBound);

	/** True when the object holds another value than its native class sets (a Blueprint subclass's defaults count as a change). */
	bool IsChangedFromPrismDefault(const UObject& Object, const FProperty& Property);

	/** Puts the native class's value back on every selected object: Reset to Default of the rows shown because they changed. */
	void ResetToPrismDefault(TSharedPtr<IPropertyHandle> Handle);

	/** True when the widget's Blueprint binds the property: a Bind function, or a binding extension such as view models. */
	bool IsBound(const UObject& Object, const TSharedRef<IPropertyHandle>& Handle);
}
