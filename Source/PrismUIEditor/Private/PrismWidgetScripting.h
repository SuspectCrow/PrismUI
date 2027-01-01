#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Templates/SubclassOf.h"

#include "PrismWidgetScripting.generated.h"

class UUIComponent;
class UWidgetBlueprint;

/** What a script that makes Widget Blueprints needs and the engine's Python API does not offer. */
UCLASS()
class UPrismWidgetScripting : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Adds a UI component, such as a Prism Menu or a Prism Tooltip, to a widget of a Widget Blueprint, as Add Component in the
	 * Details panel does. Compile the Blueprint after it.
	 *
	 * @return The component as the Blueprint keeps it, to set its properties. The one that is there when the widget has one
	 *         already. None, and a warning in the log, when it cannot be added.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Widget Scripting", meta = (DevelopmentOnly, DeterminesOutputType = "ComponentClass"))
	static UUIComponent* AddComponentToWidget(UWidgetBlueprint* WidgetBlueprint, TSubclassOf<UUIComponent> ComponentClass, FName WidgetName);
};
