#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/**
 * Prism Scroll Box in the Details panel: hides the engine's scroll bar settings (bar style, visibility, thickness,
 * padding, always show) and its analog wheel key, which the Prism bar and Right Stick Scroll replace. Its Style shows
 * only the content padding of the box's orientation, the one part of it that still works. Every other Scroll Box
 * setting stays.
 */
class FPrismScrollBoxDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	//~ IDetailCustomization
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
