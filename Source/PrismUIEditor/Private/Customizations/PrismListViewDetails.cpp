#include "Customizations/PrismListViewDetails.h"

#include "Components/ListView.h"
#include "Components/TileView.h"
#include "Customizations/PrismDetailsMark.h"
#include "Customizations/PrismEngineProperties.h"
#include "DetailLayoutBuilder.h"
#include "Widgets/PrismListView.h"
#include "Widgets/PrismTileView.h"

namespace PrismListViewDetailsPrivate
{
	// The engine's names; they are protected, so GET_MEMBER_NAME_CHECKED cannot be used. A test checks they exist.
	// With an outside scroll bar the engine builds no bar of its own and no shadow box, so none of these is read.
	const TCHAR* const ReplacedListProperties[] = {
		TEXT("ScrollBarStyle"),
		TEXT("bEnableShadowBrush"),
		TEXT("ShadowBrushStyle"),
		TEXT("ScrollBarPadding"),
	};

	/** The Prism bar collapses itself while it is not needed, like the Prism Scroll Box's and List View's. */
	const TCHAR* const ReplacedTileProperties[] = {
		TEXT("ScrollbarDisabledVisibility"),
	};

	void Hide(IDetailLayoutBuilder& DetailBuilder, const UClass* OwnerClass, const TCHAR* Name)
	{
		using namespace PrismEngineProperties;
		// No effect on a Prism list, but a value set by hand (or by a Blueprint's defaults) stays in sight so it can
		// be seen and reset. Any other object keeps the row, as its effect there is unknown.
		const FProperty* Property = FindFProperty<FProperty>(OwnerClass, Name);
		const FInEffect InEffect = [Property](const UObject& Object)
		{
			const bool bPrism = Object.IsA<UPrismListView>() || Object.IsA<UPrismTileView>();
			return !bPrism || (Property && IsChangedFromPrismDefault(Object, *Property));
		};
		HideWhileUnused(DetailBuilder, OwnerClass, FName(Name), InEffect, /*bResetToPrismDefault*/ true);
	}
}

TSharedRef<IDetailCustomization> FPrismListViewDetails::MakeListInstance()
{
	return MakeShared<FPrismListViewDetails>(/*bInTileView*/ false);
}

TSharedRef<IDetailCustomization> FPrismListViewDetails::MakeTileInstance()
{
	return MakeShared<FPrismListViewDetails>(/*bInTileView*/ true);
}

void FPrismListViewDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	PrismDetailsMark::Apply(DetailBuilder);
	using namespace PrismListViewDetailsPrivate;
	for (const TCHAR* Name : ReplacedListProperties)
	{
		Hide(DetailBuilder, UListView::StaticClass(), Name);
	}
	if (bTileView)
	{
		for (const TCHAR* Name : ReplacedTileProperties)
		{
			Hide(DetailBuilder, UTileView::StaticClass(), Name);
		}
	}
}
