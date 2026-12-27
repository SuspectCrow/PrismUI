#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismTooltipStyle.generated.h"

/**
 * The design of a Prism Tooltip: its panel, its texts and an arrow that points at the widget it belongs to. A new one
 * looks like the built-in tooltip. In a Blueprint made from Prism Tooltip it styles the parts it knows by name: "TooltipPanel"
 * (a Prism Shape), "TitleText", "BodyText" and "HintText" (Prism Text) and "IconImage" (an Image).
 */
UCLASS(BlueprintType)
class PRISMUI_API UPrismTooltipStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPrismTooltipStyle();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FPrismShapeAppearance Panel;

	/** Space between the panel's edge and what is in it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FMargin Padding = FMargin(12.f, 8.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel")
	FPrismSideTokens PaddingTokens;

	/** The body wraps at this width. A shorter text makes a narrower tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Panel", meta = (ClampMin = "0"))
	float MaxTextWidth = 320.f;

	/** Draws a triangle on the panel's edge that points at the widget. Not on a tooltip that follows the pointer. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrow")
	bool bShowArrow = false;

	/** How far the arrow reaches out of the panel. The tooltip's Offset starts at its tip. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrow", meta = (EditCondition = "bShowArrow", EditConditionHides, ClampMin = "0"))
	float ArrowLength = 6.f;

	/** Width of the arrow where it leaves the panel. Its colours are those of the panel's first fill and first stroke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arrow", meta = (EditCondition = "bShowArrow", EditConditionHides, ClampMin = "0"))
	float ArrowWidth = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName TitleTypography = TEXT("Label.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FPrismColor TitleColor = FPrismColor(FName(TEXT("Text.Primary")));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName BodyTypography = TEXT("Body.Small");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FPrismColor BodyColor = FPrismColor(FName(TEXT("Text.Primary")));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName HintTypography = TEXT("Caption");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Text")
	FPrismColor HintColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** Width and height of the icon. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icon", meta = (ClampMin = "0"))
	float IconSize = 20.f;

	/** Space between the icon and the texts, in a tooltip without a Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icon", meta = (ClampMin = "0"))
	float IconSpacing = 8.f;
};
