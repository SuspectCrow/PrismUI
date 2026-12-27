#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismButtonSounds.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismToggleStyle.generated.h"

/**
 * The design of a check box, a switch or a radio button: the box or track with its looks per state, the mark inside it,
 * and the label beside it. One asset for each of the three; Kind fills it with that control's built-in design to start from.
 */
UCLASS(BlueprintType)
class PRISMUI_API UPrismToggleStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPrismToggleStyle();

	/** Puts the built-in look and size of a control into this style. */
	void ResetToKind(EPrismIndicatorKind InKind);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	/** The control this style is for. Changing it replaces Look and Size with that control's built-in ones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	EPrismIndicatorKind Kind = EPrismIndicatorKind::Check;

	/** The box, circle or track. Its Content Color is the colour of the mark, the dot or, without Set Thumb Color, the switch's thumb. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	FPrismInteractiveLook Look;

	/** Width and height of the box, circle or track. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ClampMin = "0"))
	FVector2D Size = FVector2D(20.0, 20.0);

	/**
	 * An icon of the theme in place of the check mark or the dot, in the mark's colour. None draws the built-in one. Icons
	 * are added in the theme asset, under Icons.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark", meta = (EditCondition = "Kind == EPrismIndicatorKind::Check || Kind == EPrismIndicatorKind::Radio", EditConditionHides, GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName MarkIcon;

	/** Height of the Mark Icon as a share of the box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mark", meta = (EditCondition = "Kind == EPrismIndicatorKind::Check || Kind == EPrismIndicatorKind::Radio", EditConditionHides, ClampMin = "0", ClampMax = "1"))
	float MarkIconSize = 0.7f;

	/** Space between the switch's thumb and the edge of its track. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch", EditConditionHides, ClampMin = "0"))
	float ThumbInset = 2.f;

	/** Whether the thumb has a colour of its own. Off: it takes the Content Color of the Look, which can differ in each state. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch", EditConditionHides))
	bool bSetThumbColor = false;

	/** Colour of the thumb in every state. Opacity 0 leaves only the icon, so a picture of your own can be the thumb. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch && bSetThumbColor", EditConditionHides))
	FPrismColor ThumbColor = FPrismColor(FName(TEXT("On.Primary")));

	/**
	 * An icon of the theme on the switch's thumb while it is on. It fades over to the other one as the thumb slides. Icons
	 * are added in the theme asset, under Icons.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch", EditConditionHides, GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName ThumbIconOn;

	/** The icon on the thumb while the switch is off. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch", EditConditionHides, GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName ThumbIconOff;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch", EditConditionHides))
	FPrismColor ThumbIconColor = FPrismColor(FName(TEXT("Primary")));

	/** Height of the thumb's icons as a share of the thumb. Above 1 they reach beyond it, also over the edge of the track. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Thumb", meta = (EditCondition = "Kind == EPrismIndicatorKind::Switch", EditConditionHides, ClampMin = "0", UIMin = "0", UIMax = "2"))
	float ThumbIconSize = 0.6f;

	/** Text style of the label. It replaces the control's own Label Typography. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Label", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName LabelTypography = TEXT("Body.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Label")
	FPrismColor LabelColor = FPrismColor(FName(TEXT("Text.Primary")));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Label")
	FPrismColor LabelDisabledColor = FPrismColor(FName(TEXT("Text.Disabled")));

	/** Space between the box and the label, in a control without a Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Label")
	FPrismScalar LabelSpacing = FPrismScalar(FName(TEXT("Spacing.2")), 8.f);

	/** Whether the style also chooses the sounds. Off: each control keeps its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	bool bSetSounds = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (EditCondition = "bSetSounds", EditConditionHides, ShowOnlyInnerProperties))
	FPrismButtonSounds Sounds;
};
