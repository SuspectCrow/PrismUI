#include "Customizations/PrismScrollBoxDetails.h"

#include "Components/ScrollBox.h"
#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismEngineProperties.h"
#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "IDetailPropertyRow.h"
#include "PropertyHandle.h"
#include "Styling/SlateTypes.h"
#include "Widgets/PrismScrollBox.h"

namespace PrismScrollBoxDetailsPrivate
{
	// The engine's names; they are private, so GET_MEMBER_NAME_CHECKED cannot be used. A test checks they exist.
	const TCHAR* const ReplacedProperties[] = {
		TEXT("WidgetBarStyle"),
		TEXT("ScrollBarVisibility"),
		TEXT("ScrollbarThickness"),
		TEXT("ScrollbarPadding"),
		TEXT("AlwaysShowScrollbar"),
		TEXT("AlwaysShowScrollbarTrack"),
		TEXT("AnalogMouseWheelKey"),
	};

	const FName StyleName(TEXT("WidgetStyle"));

	/**
	 * Whether the engine's Style holds anything besides its content paddings that differs from what Prism sets. Its
	 * shadow brushes gave way to Prism's edge strips and its Bar Thickness is read by nothing, so only the paddings work.
	 */
	bool IsStyleChangedBesidesPadding(const UScrollBox& ScrollBox)
	{
		const UClass* Native = ScrollBox.GetClass();
		while (Native && !Native->HasAnyClassFlags(CLASS_Native))
		{
			Native = Native->GetSuperClass();
		}
		const UScrollBox* Defaults = Native ? Cast<UScrollBox>(Native->GetDefaultObject()) : nullptr;
		if (!Defaults || Defaults == &ScrollBox)
		{
			return false;
		}
		const FScrollBoxStyle& PrismStyle = Defaults->GetWidgetStyle();
		FScrollBoxStyle Own = ScrollBox.GetWidgetStyle();
		Own.SetVerticalScrolledContentPadding(PrismStyle.VerticalScrolledContentPadding);
		Own.SetHorizontalScrolledContentPadding(PrismStyle.HorizontalScrolledContentPadding);
		return !FScrollBoxStyle::StaticStruct()->CompareScriptStruct(&Own, &PrismStyle, PPF_None);
	}
}

TSharedRef<IDetailCustomization> FPrismScrollBoxDetails::MakeInstance()
{
	return MakeShared<FPrismScrollBoxDetails>();
}

void FPrismScrollBoxDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PrismDetailsMark::Apply(DetailBuilder);
	using namespace PrismEngineProperties;

	for (const TCHAR* Name : PrismScrollBoxDetailsPrivate::ReplacedProperties)
	{
		// No effect on a Prism Scroll Box, but a value set by hand (or by a Blueprint's defaults) stays in sight so it
		// can be seen and reset. Any other object keeps the row, as its effect there is unknown.
		const FProperty* Property = FindFProperty<FProperty>(UScrollBox::StaticClass(), Name);
		const FInEffect InEffect = [Property](const UObject& Object)
		{
			return !Object.IsA<UPrismScrollBox>() || (Property && IsChangedFromPrismDefault(Object, *Property));
		};
		HideWhileUnused(DetailBuilder, UScrollBox::StaticClass(), FName(Name), InEffect, /*bResetToPrismDefault*/ true);
	}

	// The engine's Style: while only its content paddings matter, the padding of the selected orientation stands in its
	// place. A Style changed elsewhere (or bound) shows whole, and the padding rows step aside.
	const FInEffect StyleInEffect = [](const UObject& Object)
	{
		const UScrollBox* ScrollBox = Cast<UScrollBox>(&Object);
		return !Object.IsA<UPrismScrollBox>() || !ScrollBox || PrismScrollBoxDetailsPrivate::IsStyleChangedBesidesPadding(*ScrollBox);
	};
	HideWhileUnused(DetailBuilder, UScrollBox::StaticClass(), PrismScrollBoxDetailsPrivate::StyleName, StyleInEffect, /*bResetToPrismDefault*/ true);

	const TSharedRef<IPropertyHandle> Style = DetailBuilder.GetProperty(PrismScrollBoxDetailsPrivate::StyleName, UScrollBox::StaticClass());
	if (!Style->IsValidHandle())
	{
		return;
	}
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	IDetailCategoryBuilder& Category = DetailBuilder.EditCategory(TEXT("Style"));
	const auto AddPadding = [&Category, &Objects, &StyleInEffect, &Style](FName PaddingName, EOrientation Orientation)
	{
		const TSharedPtr<IPropertyHandle> Padding = Style->GetChildHandle(PaddingName);
		if (!ensureMsgf(Padding.IsValid() && Padding->IsValidHandle(), TEXT("[Details] ScrollBoxPadding Property=%s Result=NotFound"), *PaddingName.ToString()))
		{
			return;
		}
		// Read every frame, like the hidden rows: changing Orientation or the Style swaps them at once.
		Category.AddProperty(Padding).Visibility(TAttribute<EVisibility>::CreateLambda([Objects, StyleInEffect, Style, Orientation]()
		{
			const bool bStyleShown = ShouldShow(Objects, StyleInEffect, [&Style](const UObject& Object)
			{
				return IsBound(Object, Style);
			});
			bool bOrientationSelected = false;
			for (const TWeakObjectPtr<UObject>& Object : Objects)
			{
				const UScrollBox* ScrollBox = Cast<UScrollBox>(Object.Get());
				bOrientationSelected |= ScrollBox && ScrollBox->GetOrientation() == Orientation;
			}
			return !bStyleShown && bOrientationSelected ? EVisibility::Visible : EVisibility::Collapsed;
		}));
	};
	AddPadding(GET_MEMBER_NAME_CHECKED(FScrollBoxStyle, VerticalScrolledContentPadding), Orient_Vertical);
	AddPadding(GET_MEMBER_NAME_CHECKED(FScrollBoxStyle, HorizontalScrolledContentPadding), Orient_Horizontal);
}
