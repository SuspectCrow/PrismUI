#include "Customizations/PrismScreenStackDetails.h"

#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismEngineProperties.h"
#include "DetailLayoutBuilder.h"
#include "Widgets/PrismScreenStack.h"

TSharedRef<IDetailCustomization> FPrismScreenStackDetails::MakeInstance()
{
	return MakeShared<FPrismScreenStackDetails>();
}

void FPrismScreenStackDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PrismDetailsMark::Apply(DetailBuilder);
	// The engine's names; they are protected, so GET_MEMBER_NAME_CHECKED cannot be used. A test checks they exist. The stack
	// writes both itself, so a value that differs from the default does not mean that someone set it.
	for (const TCHAR* Name : { TEXT("TransitionCurveType"), TEXT("TransitionDuration") })
	{
		PrismEngineProperties::HideWhileUnused(DetailBuilder, UCommonActivatableWidgetContainerBase::StaticClass(), FName(Name),
			[](const UObject& Object) { return !Object.IsA<UPrismScreenStack>(); }, /*bResetToPrismDefault*/ false);
	}
}
