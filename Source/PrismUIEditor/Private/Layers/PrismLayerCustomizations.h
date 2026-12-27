#pragma once

#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"

class FPrismPaintRows;
class FPropertyEditorModule;

/** Fills, strokes and shadows: one line each, wherever they are. The settings used less are behind the line's arrow. */
namespace PrismLayerCustomizations
{
	void Register(FPropertyEditorModule& PropertyEditor);
	void Unregister(FPropertyEditorModule& PropertyEditor);
}

class FPrismFillCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override;

private:
	TSharedPtr<FPrismPaintRows> Paint;
};

class FPrismStrokeCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override;

private:
	TSharedPtr<FPrismPaintRows> Paint;
};

class FPrismShadowCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override;
};
