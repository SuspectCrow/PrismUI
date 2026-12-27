#pragma once

#include "CoreMinimal.h"

class FDetailWidgetRow;
class IDetailChildrenBuilder;
class IPropertyHandle;
class IPropertyUtilities;
class SWidget;

struct FPrismLayerListArgs
{
	FText Title;
	/** Beside the button that adds a layer. */
	TSharedPtr<SWidget> End;
	/** The array's last layer is drawn on top: its row comes first, so the rows lie as the layers do. */
	bool bLastOnTop = false;
};

/**
 * One line for a fill, a stroke or a shadow in its array: an eye, what it is painted with, and at the end a button that
 * opens its other settings and one that deletes it. The panel's own handle at the left still drags it to another place.
 */
namespace PrismLayerRow
{
	/** False for a struct that is not in an array, such as a stroke's paint: that one has a row with a name. */
	bool IsLayer(const IPropertyHandle& Handle);

	/** Main is made when the row is first seen. */
	void Set(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Handle, const TSharedPtr<IPropertyUtilities>& Utilities, const FText& Search,
		TFunction<TSharedRef<SWidget>()> MakeMain);

	/** For the rows below a layer: whether it is open, or a search has to find them. */
	TFunction<bool()> MakeIsShown(const TSharedRef<IPropertyHandle>& Handle, const TSharedPtr<IPropertyUtilities>& Utilities, IDetailChildrenBuilder& Builder);

	/** The array's heading with a button that adds a layer, and its layers below. */
	void AddList(IDetailChildrenBuilder& Builder, const TSharedRef<IPropertyHandle>& Array, const FPrismLayerListArgs& Args);
}
