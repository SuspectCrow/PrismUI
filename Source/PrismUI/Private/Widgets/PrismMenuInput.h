#pragma once

#include "CoreMinimal.h"

class SWidget;
class UPrismMenuComponent;

/**
 * Listens for what opens a context menu: a right click, and the keys. One listener for every Prism Menu component on the
 * screen, before any widget sees the input: a Slate widget tells nobody its keys, and a button or a list keeps a right click
 * to itself. It looks for the component only when such a click or key comes.
 */
namespace PrismMenuInput
{
	/** Names the component whose menu a widget opens. */
	void Mark(SWidget& Widget, UPrismMenuComponent& Component);

	/** Listens for as long as there is a component on the screen. */
	void AddListener();
	void RemoveListener();
}
