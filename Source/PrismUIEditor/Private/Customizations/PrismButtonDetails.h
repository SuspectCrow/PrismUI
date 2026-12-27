#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/**
 * Prism buttons (Button, Check Box, Switch, Radio Button) in the Details panel: hides CommonUI's Style and Apply Alpha
 * On Disable while they hold Prism's values, the input action icon settings while the control has no icon, and the
 * engine's Foreground Color while nothing in the control takes it.
 */
class FPrismButtonDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	//~ IDetailCustomization
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
