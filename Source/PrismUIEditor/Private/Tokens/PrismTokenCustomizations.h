#pragma once

#include "CoreMinimal.h"
#include "IPropertyTypeCustomization.h"

class FPropertyEditorModule;

/**
 * How Prism's tokens look in every Details panel: a purple chip instead of a dropdown.
 *
 * Covers the two structs that hold a token or a value (FPrismColor, FPrismScalar), each on one row, and any FName whose
 * token list is one of UPrismThemeLibrary's, a game's own included.
 */
namespace PrismTokenCustomizations
{
	void Register(FPropertyEditorModule& PropertyEditor);
	void Unregister(FPropertyEditorModule& PropertyEditor);
}

/** A colour: [chip or hex] [opacity] [bind]. */
class FPrismColorCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override {}
};

/** A number: [chip or number] [bind]. */
class FPrismScalarCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> StructHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> StructHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override {}
};

/** A token of any kind on its own: [chip or empty box] [bind]. */
class FPrismTokenCustomization : public IPropertyTypeCustomization
{
public:
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> NameHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& Utils) override;
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> NameHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils& Utils) override {}
};
