#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

class FPropertyEditorModule;
class IDetailLayoutBuilder;

/**
 * Tells Prism's settings from Unreal's in a Details panel: Prism's categories come first, with Prism's triangle and a purple
 * line, then an "Unreal" divider with the engine's categories closed below it.
 *
 * What counts is the class that declares a property, not the name of its category. A category both use (Appearance,
 * Behavior, Layout) is split in two. The slot stays on top: it belongs to the panel around the widget.
 */
struct FPrismDetailsCategory
{
	FName Name;
	/** What its header says. */
	FText Title;
};

namespace PrismDetailsMark
{
	/** The categories Prism marks in the Details of a class, in the panel's order. */
	TArray<FPrismDetailsCategory> GetCategories(const UClass& Class);

	/** For the customization of a Prism class. The others get it from Register. */
	void Apply(IDetailLayoutBuilder& Builder);

	/** Marks every Prism widget, component and asset without a customization of its own: call it after registering those. */
	void Register(FPropertyEditorModule& PropertyEditor);
	void Unregister(FPropertyEditorModule& PropertyEditor);
}

/** For a Prism class that needs the mark and nothing else. */
class FPrismMarkDetails : public IDetailCustomization
{
public:
	virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override { PrismDetailsMark::Apply(Builder); }
};
