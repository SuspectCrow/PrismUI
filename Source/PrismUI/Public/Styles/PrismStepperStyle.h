#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismStepperStyle.generated.h"

/** The design of a Prism Stepper: the field around the value, the two arrows and the position dots. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismStepperLook
{
	GENERATED_BODY()

	FPrismStepperLook();

	/** The field around the value, and what focus and disabled change about it. It takes no clicks: the arrows do. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field")
	FPrismInteractiveLook Field;

	/** Space between the field's edge and the arrows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field")
	FMargin Padding = FMargin(4.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field")
	FPrismSideTokens PaddingTokens;

	/** The field is at least this tall. Usually a Control.Height.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Field")
	FPrismScalar MinHeight = FPrismScalar(FName(TEXT("Control.Height.Md")), 40.f);

	/** Text style of the value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Body.Medium");

	/** Colour of the placeholder, shown while nothing is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	FPrismColor PlaceholderColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** Space between the value and the arrow on each side, in a stepper without a Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value", meta = (ClampMin = "0"))
	float ValueSpacing = 8.f;

	/** An arrow button. Disabled is the look of an arrow that has nothing left on its side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows")
	FPrismInteractiveLook Arrow;

	/** Width and height of an arrow button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows", meta = (ClampMin = "0"))
	float ArrowSize = 32.f;

	/** Width and height of the arrow head inside its button. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Arrows")
	FPrismScalar ArrowHeadSize = FPrismScalar(FName(TEXT("Icon.Sm")), 16.f);

	/** Width and height of a position dot. 0 shows no dots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pips", meta = (ClampMin = "0"))
	float PipSize = 4.f;

	/** Space between two dots. They move closer when they do not all fit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pips", meta = (ClampMin = "0"))
	float PipSpacing = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pips")
	FPrismColor PipColor;

	/** The dot of the selected option. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pips")
	FPrismColor SelectedPipColor;

	/** Share of their colours' strength the dots of a disabled stepper are drawn with, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pips")
	FPrismScalar DisabledPipOpacity = FPrismScalar(FName(TEXT("Opacity.Disabled")), 0.4f);

	/** The value steps to another option. None is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName StepSound = TEXT("Sound.Tick");
};

/** A shared design for Prism Steppers: assign it to many and edit it once. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Stepper Style"))
class PRISMUI_API UPrismStepperStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismStepperLook Look;
};
