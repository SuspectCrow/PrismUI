#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "PrismShowcaseOpener.generated.h"

class UPrismShowcase;

/** Opens the Prism showcase when the level starts, and ends the game when it is closed: what the map L_PrismShowcase has in it. */
UCLASS(meta = (DisplayName = "Prism Showcase Opener"))
class PRISMUISHOWCASE_API APrismShowcaseOpener : public AInfo
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism Showcase")
	TSubclassOf<UPrismShowcase> ShowcaseClass;

protected:
	//~ AActor
	virtual void BeginPlay() override;

private:
	void Open();
	void HandleClosed();
};
