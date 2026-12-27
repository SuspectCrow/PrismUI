#include "Customizations/PrismButtonDetails.h"

#include "Blueprint/UserWidget.h"
#include "CommonButtonBase.h"
#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismEngineProperties.h"
#include "Widgets/PrismButtonBase.h"

namespace PrismButtonDetailsPrivate
{
	// The engine's names; some of these members are protected, so GET_MEMBER_NAME_CHECKED cannot reach them.
	const FName StyleName(TEXT("Style"));
	const FName ApplyAlphaOnDisableName(TEXT("bApplyAlphaOnDisable"));
	const FName HideInputActionName(TEXT("bHideInputAction"));
	const FName DisplayInputActionWhenNotInteractableName(TEXT("bDisplayInputActionWhenNotInteractable"));
	const FName HideInputActionWithKeyboardName(TEXT("bHideInputActionWithKeyboard"));
	const FName ForegroundColorName(TEXT("ForegroundColor"));

	/** A rule about Prism buttons; any other object keeps the row, as its effect is unknown. */
	PrismEngineProperties::FInEffect ForButton(TFunction<bool(const UPrismButtonBase&)> Rule)
	{
		return [Rule = MoveTemp(Rule)](const UObject& Object)
		{
			const UPrismButtonBase* Button = Cast<UPrismButtonBase>(&Object);
			return !Button || Rule(*Button);
		};
	}

	/** In effect once it holds another value than the Prism class sets; its Reset to Default puts that value back. */
	void HideWhileDefault(IDetailLayoutBuilder& DetailBuilder, FName PropertyName)
	{
		const FProperty* Property = FindFProperty<FProperty>(UCommonButtonBase::StaticClass(), PropertyName);
		PrismEngineProperties::HideWhileUnused(DetailBuilder, UCommonButtonBase::StaticClass(), PropertyName,
			ForButton([Property](const UPrismButtonBase& Button) { return !Property || PrismEngineProperties::IsChangedFromPrismDefault(Button, *Property); }),
			true);
	}
}

TSharedRef<IDetailCustomization> FPrismButtonDetails::MakeInstance()
{
	return MakeShared<FPrismButtonDetails>();
}

void FPrismButtonDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PrismDetailsMark::Apply(DetailBuilder);
	using namespace PrismButtonDetailsPrivate;
	using namespace PrismEngineProperties;

	// Another style class draws CommonUI's box behind the control; alpha on disable dims it twice.
	HideWhileDefault(DetailBuilder, StyleName);
	HideWhileDefault(DetailBuilder, ApplyAlphaOnDisableName);

	const FInEffect HasIcon = ForButton([](const UPrismButtonBase& Button) { return Button.HasInputActionWidget(); });
	for (const FName Name : { HideInputActionName, DisplayInputActionWhenNotInteractableName, HideInputActionWithKeyboardName })
	{
		HideWhileUnused(DetailBuilder, UCommonButtonBase::StaticClass(), Name, HasIcon);
	}

	HideWhileUnused(DetailBuilder, UUserWidget::StaticClass(), ForegroundColorName,
		ForButton([](const UPrismButtonBase& Button) { return Button.UsesForegroundColor(); }));
}
