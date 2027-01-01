#pragma once

#include "Containers/ArrayView.h"
#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Misc/Optional.h"

/** A style name that one kind of widget looks for in its theme when it names no style itself. */
struct FPrismDefaultStyle
{
	/** None for a control that has no such name. */
	FName Name;
	/** What the widget can use under that name, or any other. */
	const UClass* StyleClass = nullptr;
	/** For a Prism Button: the Variant that looks for the name. */
	TOptional<EPrismButtonVariant> Variant;
	/** For a check box, switch or radio button: the Kind its toggle style is meant to have. */
	TOptional<EPrismIndicatorKind> Kind;
	/** The plugin has an asset for it, which the built-in theme lists. */
	bool bInBuiltInTheme = false;
};

/** The only list of those names. Widgets, the built-in theme, the Token Editor and the theme validator read it. */
namespace PrismDefaultStyles
{
	PRISMUI_API TConstArrayView<FPrismDefaultStyle> GetAll();

	/** Null for any other name. */
	PRISMUI_API const FPrismDefaultStyle* Find(FName Name);

	/** The one of a widget whose style class is only its own: a select, a dialog, a tooltip. */
	PRISMUI_API const FPrismDefaultStyle& Get(const UClass& StyleClass);
	PRISMUI_API const FPrismDefaultStyle& GetButton(EPrismButtonVariant Variant);
	/** A kind no control has of its own, the chevron, gets one without a name. */
	PRISMUI_API FPrismDefaultStyle GetToggle(EPrismIndicatorKind Kind);
}
