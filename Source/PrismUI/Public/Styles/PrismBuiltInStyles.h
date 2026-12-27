#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Layout/Margin.h"
#include "Styles/PrismLook.h"

/** Measurements of a control size: how tall, how much padding, which text style. */
struct FPrismControlMetrics
{
	/** Theme number token of the height, and the value used when the theme does not define it. */
	FName HeightToken;
	float FallbackHeight = 40.f;
	FMargin Padding;
	FName Typography;
	/** Theme number token of the height of an icon beside the label, and the value used when the theme does not define it. */
	FName IconToken;
	float FallbackIconSize = 20.f;
};

/**
 * Looks that ship in code, so Prism widgets are usable before a project has made a single style asset.
 *
 * They are written purely in theme tokens: change the theme and they follow. A project that wants a different shape
 * for its buttons makes a style asset; one that only wants different colours edits the theme.
 */
namespace PrismBuiltInStyles
{
	/** The look of a button variant. Built on first use; the reference stays valid until the module unloads. */
	PRISMUI_API const FPrismInteractiveLook& GetButtonLook(EPrismButtonVariant Variant);

	PRISMUI_API FPrismControlMetrics GetControlMetrics(EPrismControlSize Size);

	/** The look of a check box, radio button or switch indicator. The mark is drawn in the look's content colour. */
	PRISMUI_API const FPrismInteractiveLook& GetIndicatorLook(EPrismIndicatorKind Kind);

	/** The fixed size of an indicator, in Slate units. */
	PRISMUI_API FVector2D GetIndicatorSize(EPrismIndicatorKind Kind);

	/** The look of a link in rich text: Primary text, lighter on hover, darker when pressed, the focus ring on focus. */
	PRISMUI_API const FPrismInteractiveLook& GetLinkLook();
}
