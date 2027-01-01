#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismNumberBoxStyle.generated.h"

/** The design of a Prism Number Box: the frame, the number and the "-" and "+" buttons. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismNumberBoxLook
{
	GENERATED_BODY()

	FPrismNumberBoxLook();

	/** The frame around it all, and what hover, focus and disabled change about it. It is focused while the number is typed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FPrismInteractiveLook Frame;

	/** Space between the frame's edge and what is inside. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FMargin Padding = FMargin(4.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FPrismSideTokens PaddingTokens;

	/** The box is at least this tall. Usually a Control.Height.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame")
	FPrismScalar MinHeight = FPrismScalar(FName(TEXT("Control.Height.Md")), 40.f);

	/** The box is at least this wide. It grows for a number that needs more. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Frame", meta = (ClampMin = "0"))
	float MinWidth = 180.f;

	/** Text style of the number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Number", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Body.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Number")
	FPrismColor TextColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** Colour of the number while the box is disabled. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Number")
	FPrismColor DisabledTextColor = FPrismColor(FName(TEXT("Text.Disabled")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Number")
	FPrismColor CaretColor = FPrismColor(FName(TEXT("Primary")));

	/** Background of selected digits while typing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Number")
	FPrismColor SelectionColor = FPrismColor(FName(TEXT("Primary")), 0.35f);

	/** Space between the number and the buttons, or the frame's padding without buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Number")
	FPrismScalar NumberSpacing = FPrismScalar(FName(TEXT("Spacing.2")), 8.f);

	/** The "-" and "+" buttons. Disabled is the look of one that has nothing left on its side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons")
	FPrismInteractiveLook Button;

	/** Width and height of a button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons", meta = (ClampMin = "0"))
	float ButtonSize = 32.f;

	/** Width of the "-" and "+" signs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons", meta = (ClampMin = "0"))
	float SignSize = 12.f;

	/** Thickness of the signs' lines. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons", meta = (ClampMin = "0"))
	float SignThickness = 2.f;

	/** The player moves the number a step. None is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName StepSound = TEXT("Sound.Tick");

	/** The pointer moves onto the box, or keys or a gamepad move focus to it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName HoverSound = TEXT("Sound.Hover");
};

/** A shared design for Prism Number Boxes: assign it to many and edit it once. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Number Box Style"))
class PRISMUI_API UPrismNumberBoxStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismNumberBoxLook Look;
};
