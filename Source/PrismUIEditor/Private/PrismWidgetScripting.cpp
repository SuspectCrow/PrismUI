#include "PrismWidgetScripting.h"

#include "Extensions/UIComponent.h"
#include "PrismUIModule.h"
#include "UIComponentUtils.h"
#include "UIComponentWidgetBlueprintExtension.h"
#include "WidgetBlueprint.h"

UUIComponent* UPrismWidgetScripting::AddComponentToWidget(UWidgetBlueprint* WidgetBlueprint, TSubclassOf<UUIComponent> ComponentClass, FName WidgetName)
{
	if (!IsValid(WidgetBlueprint) || !ComponentClass)
	{
		return nullptr;
	}
	const auto Find = [WidgetBlueprint, &ComponentClass, WidgetName]() -> UUIComponent*
	{
		const UUIComponentWidgetBlueprintExtension* Added = UWidgetBlueprintExtension::GetExtension<UUIComponentWidgetBlueprintExtension>(WidgetBlueprint);
		return Added ? Added->GetComponent(ComponentClass, WidgetName) : nullptr;
	};
	if (UUIComponent* Existing = Find())
	{
		return Existing;
	}
	FText Error;
	FUIComponentUtils::AddComponent(nullptr, WidgetBlueprint, ComponentClass, WidgetName, Error);
	UUIComponent* Component = Find();
	if (!Component)
	{
		UE_LOG(LogPrismUI, Warning, TEXT("[WidgetScripting] AddComponent Blueprint=%s Widget=%s Class=%s Result=%s"), *WidgetBlueprint->GetName(), *WidgetName.ToString(),
			*ComponentClass->GetName(), *Error.ToString());
	}
	return Component;
}
