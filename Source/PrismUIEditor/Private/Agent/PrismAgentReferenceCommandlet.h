#pragma once

#include "Commandlets/Commandlet.h"
#include "CoreMinimal.h"
#include "PrismAgentReferenceCommandlet.generated.h"

/** Writes the reference pages in Plugins/PrismUI/AI again, after a change of a Prism class or its comments: -run=PrismAgentReference. */
UCLASS()
class UPrismAgentReferenceCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
