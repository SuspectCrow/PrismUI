#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PrismRichTextTestListener.generated.h"

/** For the automation tests only: records the ids a Prism Rich Text's On Link Clicked (a dynamic delegate) sends. */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismRichTextTestListener : public UObject
{
	GENERATED_BODY()

public:
	UFUNCTION()
	void HandleLinkClicked(FName LinkId) { ClickedIds.Add(LinkId); }

	TArray<FName> ClickedIds;
};
