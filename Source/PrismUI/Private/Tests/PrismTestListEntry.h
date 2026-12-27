#pragma once

#include "CoreMinimal.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "Widgets/PrismButton.h"
#include "Widgets/PrismNativeTree.h"
#include "PrismTestListEntry.generated.h"

/**
 * For the automation tests only: a Prism Button that is a list entry, as a designer's row Blueprint would be. Lists
 * in editor builds accept a C++ entry class only while the test marks it as cooked.
 */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTestListEntry : public UPrismButton, public IUserObjectListEntry
{
	GENERATED_BODY()
};

/**
 * For the automation tests only: a user widget holding one list. A list makes its entries as children of the user
 * widget it is in, so a list on its own cannot make any.
 */
UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPrismTestListHost : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override
	{
		PrismNativeTree::CreateIfNative(*this);
		return Super::Initialize();
	}
};
