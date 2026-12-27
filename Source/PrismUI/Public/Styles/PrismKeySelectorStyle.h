#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismKeyHintStyle.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismKeySelectorStyle.generated.h"

/**
 * The design of a Prism Key Selector: a button around a key chip. While the selector waits for a key, the button shows
 * its Selected state and the chip's strip shows the time left.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismKeySelectorLook
{
	GENERATED_BODY()

	FPrismKeySelectorLook();

	/** The button around the chip, state by state. Selected is the look while waiting for a key. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	FPrismInteractiveLook Button;

	/** Space between the button's edge and the chip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	FMargin Padding = FMargin(6.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button")
	FPrismSideTokens PaddingTokens;

	/** The button is at least this wide, so a row of selectors lines up whatever their keys. 0 leaves it to the chip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Button", meta = (ClampMin = "0"))
	float MinWidth = 120.f;

	/** The chip with the key's name. Its Hold Fill is the strip that empties as the time to press a key runs out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip")
	FPrismKeyHintLook Chip;

	/**
	 * A combo has a chip per key ("Ctrl" + "H"), so its keys can show their icons. The chip's Combo settings space them.
	 * Off: one chip with the whole combo.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip")
	bool bChipPerKey = false;

	/** Between the parts of a combo on one chip: "Ctrl + Shift + H". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chip")
	FText ComboSeparator;

	/** A key is chosen. None is silent, as for each of these. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName SelectedSound = TEXT("Sound.Toggle");

	/** A key that cannot be chosen is pressed: a blocked one, or one of the other device. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName RefusedSound = TEXT("Sound.Error");

	/** The wait ends without a key: a cancel key, or no time left. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName CancelledSound = TEXT("Sound.Back");
};

/** A Prism Key Selector design as an asset, to share between the selectors of a settings screen. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Key Selector Style"))
class PRISMUI_API UPrismKeySelectorStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismKeySelectorLook Look;
};
