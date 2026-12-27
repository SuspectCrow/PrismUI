#pragma once

#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"

class FPropertyEditorModule;

/**
 * How Prism's paddings, corner radii and sizes look in every Details panel: one row with as few boxes as it takes.
 * The engine's FMargin gets the same row where a Prism class or struct holds it, and in the slot of a Prism widget, where the
 * padding is the widget's margin. Everywhere else it stays as it is.
 */
namespace PrismLayoutCustomizations
{
	void Register(FPropertyEditorModule& PropertyEditor);
	void Unregister(FPropertyEditorModule& PropertyEditor);
}

/** FPrismPadding, FPrismCornerRadius and Prism's FMargins: a button at the end of the row opens the four numbers. */
class FPrismSidesCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override;

private:
	TSharedPtr<class FPrismSides> Sides;
	bool bCorners = false;
};

/** FPrismSizeConstraints: width and height, with the min, the max and the ratio below only when they are set. */
class FPrismSizeCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override;

private:
	TSharedPtr<class FPrismSizeLimits> Limits;
};
