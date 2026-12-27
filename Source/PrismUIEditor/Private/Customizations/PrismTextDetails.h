#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/**
 * Prism Text in the Details panel: hides the engine's Font, Line Height Percentage, Transform Policy and Color and
 * Opacity while a theme text style or a Prism colour sets them, and the engine's own shadow while it is unchanged
 * (Prism draws shadows under Effects).
 */
class FPrismTextDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	//~ IDetailCustomization
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
