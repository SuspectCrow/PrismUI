#pragma once

#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"

class FPrismGradientEditSession;
class IPropertyHandle;

/**
 * Details of FPrismGradient (a Prism Text's or a Text Style's Text Gradient): the gradient's own row shows its stops as
 * a preview strip that opens the gradient window when clicked, in place of the stop array. Its shape and blend keep
 * their usual rows. A note says when the effects' Material is not drawn because the gradient takes its place.
 */
class FPrismGradientCustomization : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeInstance();

	/** True when the object has text effects with a Material, which a text gradient takes the place of. */
	static bool HasEffectsMaterial(const UObject& Object);

	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override;

private:
	EVisibility GetEffectsNoteVisibility() const;

	TSharedPtr<IPropertyHandle> GradientHandle;
	TSharedPtr<FPrismGradientEditSession> Session;
};
