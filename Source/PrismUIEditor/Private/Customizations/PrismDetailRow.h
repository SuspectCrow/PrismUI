#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class FDetailWidgetRow;
class IPropertyHandle;

/** The rows of Prism's own property types: the property's name, and a control that takes the whole value column. */
namespace PrismDetailRow
{
	void Set(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Handle, const TSharedRef<SWidget>& Value);

	/** The engine's own control, for a struct without the members its customization was written for. */
	void SetPlain(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Handle);
}
