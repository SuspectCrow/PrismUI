#pragma once

#include "CoreMinimal.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismNamedStyle.generated.h"

class UWidget;

/**
 * A widget's hold on a style its theme names (the theme's Styles list). The widget resolves it whenever it refreshes its
 * look, which a theme change makes it do, and reads the asset in between.
 */
USTRUCT()
struct PRISMUI_API FPrismNamedStyle
{
	GENERATED_BODY()

	/**
	 * Finds the style in the widget's theme. A name that is missing, empty or of another kind of style gives none, with one
	 * warning per name. While the asset loads the one before stays, so the widget does not flash another look.
	 */
	void Resolve(const UWidget& Widget, FName Name, const UClass& StyleClass);

	/** The style found, or null. StyleType is the class it was resolved with. */
	template <typename StyleType>
	const StyleType* Get() const
	{
		return Cast<StyleType>(Asset);
	}

private:
	UPROPERTY(Transient)
	TObjectPtr<UPrismStyleAsset> Asset;

	/** The name the last warning was about. */
	FName WarnedName;
};
