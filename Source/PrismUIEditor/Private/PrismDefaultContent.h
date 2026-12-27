#pragma once

#include "CoreMinimal.h"

class UWidgetBlueprint;

/**
 * Fills a new Widget Blueprint made from a Prism widget with that widget's ready layout, so the designer starts from
 * the parts and look the widget has without a Blueprint (a Prism Dialog's backdrop, panel, texts and button row; a
 * Prism Button's background and label) instead of an empty canvas. Only on creation: reparenting never changes a
 * Blueprint's content.
 */
namespace PrismDefaultContent
{
	/** Listens for new Widget Blueprints. */
	void Register();
	void Unregister();

	/**
	 * Gives the Blueprint the ready layout of its parent class. Only for a parent that is a C++ widget which builds a
	 * layout: one of Prism UI's own, or one of another plugin with the class metadata PrismReadyLayout. And only while
	 * the Blueprint's tree is empty or holds the one panel the engine adds. Returns true when it filled the tree.
	 */
	bool Fill(UWidgetBlueprint& Blueprint, UClass* ParentClass);
}
