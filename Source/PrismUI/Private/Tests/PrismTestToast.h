#pragma once

#include "CoreMinimal.h"
#include "Widgets/PrismToast.h"
#include "PrismTestToast.generated.h"

/** A toast that does something as it is constructed, as a Blueprint's Event Construct can. Only for tests. */
UCLASS(NotBlueprintable, HideDropdown, Transient)
class UPrismTestToast : public UPrismToast
{
	GENERATED_BODY()

public:
	UPrismTestToast(const FObjectInitializer& ObjectInitializer)
		: Super(ObjectInitializer)
	{
	}

	inline static TFunction<void()> OnConstructed;

protected:
	virtual void NativeConstruct() override
	{
		Super::NativeConstruct();
		if (OnConstructed)
		{
			OnConstructed();
		}
	}
};
