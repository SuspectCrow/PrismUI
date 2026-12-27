#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/** Prism Screen Stack in the Details panel: hides CommonUI's transition time and curve, which the theme's replace. */
class FPrismScreenStackDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	//~ IDetailCustomization
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
