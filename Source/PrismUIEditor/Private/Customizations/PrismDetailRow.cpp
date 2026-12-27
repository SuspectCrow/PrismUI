#include "Customizations/PrismDetailRow.h"

#include "DetailWidgetRow.h"
#include "PropertyHandle.h"

namespace PrismDetailRowPrivate
{
	constexpr float MinWidth = 180.f;
}

void PrismDetailRow::Set(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Handle, const TSharedRef<SWidget>& Value)
{
	Row
	.NameContent()
	[
		Handle->CreatePropertyNameWidget()
	]
	.ValueContent()
	.HAlign(HAlign_Fill)
	.VAlign(VAlign_Center)
	.MinDesiredWidth(PrismDetailRowPrivate::MinWidth)
	[
		Value
	];
}

void PrismDetailRow::SetPlain(FDetailWidgetRow& Row, const TSharedRef<IPropertyHandle>& Handle)
{
	Set(Row, Handle, Handle->CreatePropertyValueWidget(false));
}
