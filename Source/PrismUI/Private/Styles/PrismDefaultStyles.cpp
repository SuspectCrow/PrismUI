#include "Styles/PrismDefaultStyles.h"

#include "Styles/PrismCarouselStyle.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismDragStyle.h"
#include "Styles/PrismMenuStyle.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismToggleStyle.h"
#include "Styles/PrismTooltipStyle.h"

namespace PrismDefaultStylesPrivate
{
	FPrismDefaultStyle MakeButton(const TCHAR* Name, EPrismButtonVariant Variant)
	{
		return { FName(Name), UPrismButtonStyle::StaticClass(), Variant, {}, /*bInBuiltInTheme*/ true };
	}

	template <typename StyleType>
	FPrismDefaultStyle Make(const TCHAR* Name, bool bInBuiltInTheme)
	{
		return { FName(Name), StyleType::StaticClass(), {}, {}, bInBuiltInTheme };
	}

	FPrismDefaultStyle MakeToggle(const TCHAR* Name, EPrismIndicatorKind Kind)
	{
		return { FName(Name), UPrismToggleStyle::StaticClass(), {}, Kind, /*bInBuiltInTheme*/ false };
	}
}

TConstArrayView<FPrismDefaultStyle> PrismDefaultStyles::GetAll()
{
	using namespace PrismDefaultStylesPrivate;
	static const TArray<FPrismDefaultStyle> Styles = {
		MakeButton(TEXT("Button.Primary"), EPrismButtonVariant::Primary),
		MakeButton(TEXT("Button.Secondary"), EPrismButtonVariant::Secondary),
		MakeButton(TEXT("Button.Outline"), EPrismButtonVariant::Outline),
		MakeButton(TEXT("Button.Ghost"), EPrismButtonVariant::Ghost),
		MakeButton(TEXT("Button.Danger"), EPrismButtonVariant::Danger),
		MakeButton(TEXT("Button.Tab"), EPrismButtonVariant::Tab),
		Make<UPrismSelectStyle>(TEXT("Select.Default"), true),
		Make<UPrismSectionStyle>(TEXT("Section.Default"), true),
		Make<UPrismDialogStyle>(TEXT("Dialog.Default"), true),
		Make<UPrismMenuStyle>(TEXT("Menu.Default"), true),
		Make<UPrismCarouselStyle>(TEXT("Carousel.Default"), true),
		Make<UPrismNumberBoxStyle>(TEXT("NumberBox.Default"), true),
		Make<UPrismDragStyle>(TEXT("Drag.Default"), true),
		Make<UPrismTooltipStyle>(TEXT("Tooltip.Default"), false),
		MakeToggle(TEXT("CheckBox.Default"), EPrismIndicatorKind::Check),
		MakeToggle(TEXT("Switch.Default"), EPrismIndicatorKind::Switch),
		MakeToggle(TEXT("RadioButton.Default"), EPrismIndicatorKind::Radio),
	};
	return Styles;
}

const FPrismDefaultStyle* PrismDefaultStyles::Find(FName Name)
{
	return Name.IsNone() ? nullptr : GetAll().FindByPredicate([Name](const FPrismDefaultStyle& Style) { return Style.Name == Name; });
}

const FPrismDefaultStyle& PrismDefaultStyles::Get(const UClass& StyleClass)
{
	const FPrismDefaultStyle* Found = GetAll().FindByPredicate([&StyleClass](const FPrismDefaultStyle& Style) { return Style.StyleClass == &StyleClass; });
	checkf(Found && !Found->Variant.IsSet() && !Found->Kind.IsSet(), TEXT("%s has no default style name of its own"), *StyleClass.GetName());
	return *Found;
}

const FPrismDefaultStyle& PrismDefaultStyles::GetButton(EPrismButtonVariant Variant)
{
	const FPrismDefaultStyle* Found = GetAll().FindByPredicate([Variant](const FPrismDefaultStyle& Style) { return Style.Variant == Variant; });
	checkf(Found, TEXT("Variant %d has no default style name"), static_cast<int32>(Variant));
	return *Found;
}

FPrismDefaultStyle PrismDefaultStyles::GetToggle(EPrismIndicatorKind Kind)
{
	const FPrismDefaultStyle* Found = GetAll().FindByPredicate([Kind](const FPrismDefaultStyle& Style) { return Style.Kind == Kind; });
	return Found ? *Found : FPrismDefaultStyle{ NAME_None, UPrismToggleStyle::StaticClass(), {}, Kind, false };
}
