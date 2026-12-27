#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "PrismInputSubsystem.generated.h"

/**
 * Gives every local player the UI's input mappings (Project Settings > Prism UI > UI Mapping Context): the keys of
 * accept and back that CommonUI and the Prism action bar look up. Added when the player gets a player controller,
 * which is when its input exists, and again for each new controller.
 */
UCLASS()
class PRISMUI_API UPrismInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void PlayerControllerChanged(APlayerController* NewPlayerController) override;

	/** Adds the UI mapping context to this player's input now. Returns false when there is none to add or no input yet. */
	bool AddUIMappingContext();
};
