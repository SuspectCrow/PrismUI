#pragma once

#include "CoreMinimal.h"
#include "IDetailCustomization.h"

/**
 * Prism List View and Prism Tile View in the Details panel: hides the engine's scroll bar settings (bar style, bar
 * padding, shadow brushes and, on a tile view, the bar's visibility while it is not needed), which the Prism bar and
 * its edge strips replace. Every other list setting stays.
 */
class FPrismListViewDetails : public IDetailCustomization
{
public:
	static TSharedRef<IDetailCustomization> MakeListInstance();
	static TSharedRef<IDetailCustomization> MakeTileInstance();

	explicit FPrismListViewDetails(bool bInTileView) : bTileView(bInTileView) {}

	//~ IDetailCustomization
	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	bool bTileView = false;
};
