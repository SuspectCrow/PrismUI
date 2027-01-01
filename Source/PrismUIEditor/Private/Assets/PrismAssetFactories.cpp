#include "Assets/PrismAssetFactories.h"

#include "AssetDefinition.h"
#include "ClassViewerFilter.h"
#include "ClassViewerModule.h"
#include "Core/PrismTheme.h"
#include "Kismet2/SClassPickerDialog.h"
#include "Styles/PrismBadgeStyle.h"
#include "Styles/PrismCarouselStyle.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Styles/PrismKeyHintStyle.h"
#include "Styles/PrismKeySelectorStyle.h"
#include "Styles/PrismLayeredBarStyle.h"
#include "Styles/PrismMenuStyle.h"
#include "Styles/PrismDragStyle.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "Styles/PrismProgressBarStyle.h"
#include "Styles/PrismScrollStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Styles/PrismSkeletonStyle.h"
#include "Styles/PrismSpinnerStyle.h"
#include "Styles/PrismStepperStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismTextInputStyle.h"
#include "Styles/PrismTextStyle.h"
#include "Styles/PrismToastStyle.h"
#include "Styles/PrismToggleStyle.h"
#include "Styles/PrismTooltipStyle.h"
#include "Widgets/PrismSlider.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(PrismAssetFactories)

#define LOCTEXT_NAMESPACE "PrismAssetDefinitions"

namespace PrismAssetFactoriesPrivate
{
	constexpr EClassFlags HiddenClasses = CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists | CLASS_HideDropDown;

	class FStyleFilter : public IClassViewerFilter
	{
	public:
		virtual bool IsClassAllowed(const FClassViewerInitializationOptions&, const UClass* Class, TSharedRef<FClassViewerFilterFuncs>) override
		{
			return UPrismStyleFactory::CanMake(*Class);
		}

		virtual bool IsUnloadedClassAllowed(const FClassViewerInitializationOptions&, const TSharedRef<const IUnloadedBlueprintData> Class, TSharedRef<FClassViewerFilterFuncs>) override
		{
			return Class->IsChildOf(UPrismStyleAsset::StaticClass()) && !Class->HasAnyClassFlags(HiddenClasses);
		}
	};
}

UPrismThemeFactory::UPrismThemeFactory()
{
	SupportedClass = UPrismTheme::StaticClass();
}

UPrismKeyGlyphsFactory::UPrismKeyGlyphsFactory()
{
	SupportedClass = UPrismKeyGlyphs::StaticClass();
}

UPrismStyleFactory::UPrismStyleFactory()
{
	SupportedClass = UPrismStyleAsset::StaticClass();
}

bool UPrismStyleFactory::CanMake(const UClass& Class)
{
	return Class.IsChildOf<UPrismStyleAsset>() && !Class.HasAnyClassFlags(PrismAssetFactoriesPrivate::HiddenClasses) && Class.CanCreateAssetOfClass();
}

bool UPrismStyleFactory::ConfigureProperties()
{
	StyleClass = nullptr;
	FModuleManager::LoadModuleChecked<FClassViewerModule>(TEXT("ClassViewer"));
	FClassViewerInitializationOptions Options;
	Options.Mode = EClassViewerMode::ClassPicker;
	Options.NameTypeToDisplay = EClassViewerNameTypeToDisplay::DisplayName;
	Options.ClassFilters.Add(MakeShared<PrismAssetFactoriesPrivate::FStyleFilter>());
	UClass* Chosen = nullptr;
	if (!SClassPickerDialog::PickClass(LOCTEXT("PickStyle", "Pick a Style Class"), Options, Chosen, UPrismStyleAsset::StaticClass()) || !Chosen)
	{
		return false;
	}
	StyleClass = Chosen;
	return true;
}

UObject* UPrismStyleFactory::FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	// Without the list, from a script for one, the class comes from the caller.
	UClass* const Made = StyleClass ? StyleClass.Get() : Class;
	return Made && CanMake(*Made) ? Super::FactoryCreateNew(Made, InParent, Name, Flags, Context, Warn) : nullptr;
}

FString UPrismStyleFactory::GetDefaultNewAssetName() const
{
	return MakeAssetName(StyleClass ? *StyleClass.Get() : *GetSupportedClass());
}

FText UPrismStyleFactory::GetDisplayName() const
{
	return LOCTEXT("Style", "Prism Style");
}

TArray<FAssetCategoryPath> UPrismStyleFactory::GetAssetMenuPathsForCategory(FName) const
{
	return { FAssetCategoryPath(LOCTEXT("PrismUICategory", "Prism UI")) };
}

UPrismBadgeStyleFactory::UPrismBadgeStyleFactory()
{
	SupportedClass = UPrismBadgeStyle::StaticClass();
}

UPrismDialogStyleFactory::UPrismDialogStyleFactory()
{
	SupportedClass = UPrismDialogStyle::StaticClass();
}

UPrismKeyHintStyleFactory::UPrismKeyHintStyleFactory()
{
	SupportedClass = UPrismKeyHintStyle::StaticClass();
}

UPrismKeySelectorStyleFactory::UPrismKeySelectorStyleFactory()
{
	SupportedClass = UPrismKeySelectorStyle::StaticClass();
}

UPrismLayeredBarStyleFactory::UPrismLayeredBarStyleFactory()
{
	SupportedClass = UPrismLayeredBarStyle::StaticClass();
}

UPrismMenuStyleFactory::UPrismMenuStyleFactory()
{
	SupportedClass = UPrismMenuStyle::StaticClass();
}

UPrismProgressBarStyleFactory::UPrismProgressBarStyleFactory()
{
	SupportedClass = UPrismProgressBarStyle::StaticClass();
}

UPrismScrollStyleFactory::UPrismScrollStyleFactory()
{
	SupportedClass = UPrismScrollStyle::StaticClass();
}

UPrismSectionStyleFactory::UPrismSectionStyleFactory()
{
	SupportedClass = UPrismSectionStyle::StaticClass();
}

UPrismSelectStyleFactory::UPrismSelectStyleFactory()
{
	SupportedClass = UPrismSelectStyle::StaticClass();
}

UPrismSkeletonStyleFactory::UPrismSkeletonStyleFactory()
{
	SupportedClass = UPrismSkeletonStyle::StaticClass();
}

UPrismSpinnerStyleFactory::UPrismSpinnerStyleFactory()
{
	SupportedClass = UPrismSpinnerStyle::StaticClass();
}

UPrismStepperStyleFactory::UPrismStepperStyleFactory()
{
	SupportedClass = UPrismStepperStyle::StaticClass();
}

UPrismTextInputStyleFactory::UPrismTextInputStyleFactory()
{
	SupportedClass = UPrismTextInputStyle::StaticClass();
}

UPrismTextStyleFactory::UPrismTextStyleFactory()
{
	SupportedClass = UPrismTextStyle::StaticClass();
}

UPrismToastStyleFactory::UPrismToastStyleFactory()
{
	SupportedClass = UPrismToastStyle::StaticClass();
}

UPrismToggleStyleFactory::UPrismToggleStyleFactory()
{
	SupportedClass = UPrismToggleStyle::StaticClass();
}

UPrismTooltipStyleFactory::UPrismTooltipStyleFactory()
{
	SupportedClass = UPrismTooltipStyle::StaticClass();
}

UPrismShapeStyleFactory::UPrismShapeStyleFactory()
{
	SupportedClass = UPrismShapeStyle::StaticClass();
}

UPrismInteractiveStyleFactory::UPrismInteractiveStyleFactory()
{
	SupportedClass = UPrismInteractiveStyle::StaticClass();
}

UPrismButtonStyleFactory::UPrismButtonStyleFactory()
{
	SupportedClass = UPrismButtonStyle::StaticClass();
}

UPrismCarouselStyleFactory::UPrismCarouselStyleFactory()
{
	SupportedClass = UPrismCarouselStyle::StaticClass();
}

UPrismDragStyleFactory::UPrismDragStyleFactory()
{
	SupportedClass = UPrismDragStyle::StaticClass();
}

UPrismNumberBoxStyleFactory::UPrismNumberBoxStyleFactory()
{
	SupportedClass = UPrismNumberBoxStyle::StaticClass();
}

UPrismSliderStyleFactory::UPrismSliderStyleFactory()
{
	SupportedClass = UPrismSliderStyle::StaticClass();
}

#undef LOCTEXT_NAMESPACE
