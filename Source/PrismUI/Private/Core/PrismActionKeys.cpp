#include "Core/PrismActionKeys.h"

#include "Components/Widget.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"

bool PrismActionKeys::IsMapped(const UInputAction& Action, const UWidget* Widget, const FKey& Key)
{
	const ULocalPlayer* Player = Widget ? Widget->GetOwningLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* EnhancedInput = Player ? Player->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>() : nullptr;
	return EnhancedInput && EnhancedInput->QueryKeysMappedToAction(&Action).Contains(Key);
}
