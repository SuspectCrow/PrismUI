#pragma once

#include "CoreMinimal.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismNamedStyle.generated.h"

class UWidget;
struct FPrismDefaultStyle;

/**
 * A widget's hold on a style its theme names (the theme's Styles list). The widget resolves it whenever it refreshes its
 * look, which a theme change makes it do, and reads the asset in between.
 */
USTRUCT()
struct PRISMUI_API FPrismNamedStyle
{
	GENERATED_BODY()

	/**
	 * Finds the theme's style for a widget: none while the widget has a style asset of its own, else the one with the
	 * widget's name for it, else the one with the default name for its kind of widget.
	 *
	 * A name that is missing, empty or of another kind of style is passed over, with one warning per name. A theme need not
	 * have the default one: only another kind of style under it is worth a warning. While an asset loads the one before
	 * stays, so the widget does not flash another look.
	 *
	 * bUseDefault: false for a widget with a look of its own, which the theme's default must not replace.
	 */
	void Resolve(const UWidget& Widget, const UPrismStyleAsset* Own, FName Name, const FPrismDefaultStyle& Default, bool bUseDefault = true);

	/** Lets go of the style, for a widget that asks the theme for none. */
	void Reset();

	/** The style found, or null. StyleType is the class it was resolved with. */
	template <typename StyleType>
	const StyleType* Get() const
	{
		return Cast<StyleType>(Asset);
	}

	/** The style found has the default name: the widget did not ask for it. */
	bool IsDefault() const { return Asset && bDefault; }

	/** Whether a widget's own look is the one its class starts with, so that the theme's default may take its place. */
	template <typename LookType>
	static bool IsUntouched(const LookType& Look, const LookType& Initial)
	{
		return LookType::StaticStruct()->CompareScriptStruct(&Look, &Initial, PPF_None);
	}

private:
	/** False when the theme has no usable style of this name. */
	bool Find(const UWidget& Widget, FName Name, const UClass& StyleClass, bool bIsDefault);
	void CheckKind(const UWidget& Widget, const UPrismStyleAsset* Used, const FPrismDefaultStyle& Default);

	UPROPERTY(Transient)
	TObjectPtr<UPrismStyleAsset> Asset;

	bool bDefault = false;

	/** The names the last warnings were about: the widget's and the default one. */
	FName WarnedName;
	FName WarnedDefault;
	/** The style the last warning about a Kind was about. */
	TWeakObjectPtr<const UPrismStyleAsset> WarnedKind;
};
