#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PrismShowcasePage.generated.h"

/**
 * A page of the Prism showcase. It puts buttons into the states that only code can give them, so a page can show a
 * selected or a loading button beside the others.
 */
UCLASS(Abstract, meta = (DisplayName = "Prism Showcase Page"))
class PRISMUISHOWCASE_API UPrismShowcasePage : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Names of the Prism controls on this page that look selected. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<FName> SelectedControls;

	/** Names of the Prism controls on this page that are loading all the time. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Prism Showcase")
	TArray<FName> LoadingControls;

protected:
	//~ UUserWidget
	virtual void NativeConstruct() override;
};
