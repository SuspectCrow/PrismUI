#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismKeyHintStyle.generated.h"

/** The design of a Prism Key Hint: the chip, the key's text in it and the strip that fills while a key is held. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismKeyHintLook
{
	GENERATED_BODY()

	FPrismKeyHintLook();

	/** The chip behind the key's text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip")
	FPrismShapeAppearance Chip;

	/** Space between the chip's edge and the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip")
	FMargin Padding = FMargin(6.f, 2.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip")
	FPrismSideTokens PaddingTokens;

	/** The chip is at least this wide and tall, so one-letter keys make a square, not a sliver. 0 leaves it to the text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip", meta = (ClampMin = "0"))
	FVector2D MinSize = FVector2D(24.f, 24.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Label.Small");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FPrismColor TextColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** Height of a key's icon, for keys that have one in the Prism Key Glyphs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icon")
	FPrismScalar IconSize = FPrismScalar(FName(TEXT("Icon.Xl")), 32.f);

	/**
	 * Multiplied with the icon's colours. Key icons are mostly white shapes, so the text's colour keeps them readable on
	 * dark and light themes; use white for icons with colours of their own.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icon")
	FPrismColor IconColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** Between the chips of a combo, in the chip's text style: "Ctrl" + "H". Empty leaves only the space. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo")
	FText ChipSeparator;

	/** Space between the chips of a combo, and around the separator. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo", meta = (ClampMin = "0"))
	float ChipSpacing = 4.f;

	/** Fills the chip from the left while a hold action is held, as far as the hold has come. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hold")
	FPrismShapeAppearance HoldFill;
};

/** A Prism Key Hint design as an asset, to share between hints and action bars. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Key Hint Style"))
class PRISMUI_API UPrismKeyHintStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismKeyHintLook Look;
};
