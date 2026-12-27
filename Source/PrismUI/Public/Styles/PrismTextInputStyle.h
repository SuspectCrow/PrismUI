#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismTextInputStyle.generated.h"

/**
 * The design of a text input. The frame, the typed text, the hint, the caret, the selection and the error message
 * are styled separately: the hint has its own font and colour instead of being a faded copy of the text.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTextInputLook
{
	GENERATED_BODY()

	FPrismTextInputLook();

	/** The frame and what hover, focus, error and disabled change about it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FPrismInteractiveLook Frame;

	/** Space between the frame's edge and the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FMargin Padding = FMargin(12.f, 8.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FPrismSideTokens PaddingTokens;

	/** The input is at least this tall. Usually a Control.Height.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FPrismScalar MinHeight = FPrismScalar(FName(TEXT("Control.Height.Md")), 40.f);

	/** Text style of what is typed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName TextTypography = TEXT("Body.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FPrismColor TextColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** Colour of the typed text while the input is disabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FPrismColor DisabledTextColor = FPrismColor(FName(TEXT("Text.Disabled")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FPrismColor CaretColor = FPrismColor(FName(TEXT("Primary")));

	/** Background of selected text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FPrismColor SelectionColor = FPrismColor(FName(TEXT("Primary")), 0.35f);

	/** Text style of the hint. None uses the text's style. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hint", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName HintTypography;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hint")
	FPrismColor HintColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** Multiplies the hint colour's alpha. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hint")
	FPrismScalar HintOpacity = FPrismScalar(FName(TEXT("Opacity.Hint")), 0.6f);

	/** Colour of the leading icon and the clear button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons")
	FPrismColor IconColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** Size of the leading icon. The clear button is a glyph in the text's font. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons")
	FPrismScalar IconSize = FPrismScalar(FName(TEXT("Icon.Sm")), 16.f);

	/** Space between an icon and the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icons")
	FPrismScalar IconSpacing = FPrismScalar(FName(TEXT("Spacing.2")), 8.f);

	/** Text style of the error message under the frame. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Error", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName ErrorTypography = TEXT("Caption");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Error")
	FPrismColor ErrorColor = FPrismColor(FName(TEXT("Error")));

	/** Space between the frame and the error message. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Error")
	FPrismScalar ErrorSpacing = FPrismScalar(FName(TEXT("Spacing.1")), 4.f);
};

UCLASS(BlueprintType)
class PRISMUI_API UPrismTextInputStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismTextInputLook Look;
};
