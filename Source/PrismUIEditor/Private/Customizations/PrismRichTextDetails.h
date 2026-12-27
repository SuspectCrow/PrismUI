#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/**
 * Prism Rich Text in the Details panel: hides the engine's default style settings (Override Default Style, Default
 * Text Style Override, CommonUI's style class), Transform Policy and Line Height Percentage while a theme text style
 * sets them. The Text Style Set and decorators stay: their rows and tags still work.
 */
class FPrismRichTextDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeInstance();

	//~ IDetailCustomization
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;
};
