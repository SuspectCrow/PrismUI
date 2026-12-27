#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismDialogStyle.generated.h"

/**
 * The design of a Prism Dialog: the darkened screen behind it, its panel, its texts, its buttons' spacing and how it
 * comes and goes. In a Blueprint made from Prism Dialog it styles the parts it knows by name (see Prism Dialog).
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismDialogLook
{
	GENERATED_BODY()

	FPrismDialogLook();

	/** What covers the screen behind the dialog. Background Blur blurs the game under it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Backdrop")
	FPrismShapeAppearance Backdrop;

	/** The dialog's panel: fills, corners, border and shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FPrismShapeAppearance Panel;

	/** Space between the panel's edge and its content. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FMargin PanelPadding = FMargin(24.f);

	/** A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FPrismSideTokens PanelPaddingTokens;

	/** The panel is never wider than this; the body wraps inside it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel", meta = (ClampMin = "0"))
	float PanelMaxWidth = 480.f;

	/** Text style of the title. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName TitleTypography = TEXT("Heading.Small");

	/** Text style of the body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName BodyTypography = TEXT("Body.Medium");

	/** Space between the title and the body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (ClampMin = "0"))
	float TitleSpacing = 8.f;

	/** Space between the text and the buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons", meta = (ClampMin = "0"))
	float ButtonsSpacing = 24.f;

	/** Space between two buttons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons", meta = (ClampMin = "0"))
	float ButtonSpacing = 8.f;

	/** Where the row of buttons sits in the panel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buttons")
	TEnumAsByte<EHorizontalAlignment> ButtonAlignment = HAlign_Right;

	/** How the dialog fades in when it opens and out when it closes. 0 seconds shows and hides it at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	FPrismTransition Transition = FPrismTransition(TEXT("Duration.Normal"), 0.18f, TEXT("Easing.Standard"));

	/** The panel's size as it starts to open (and as it ends closing), growing to full size with the fade. 1 is no change. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.5", ClampMax = "1.5", UIMin = "0.8", UIMax = "1.2"))
	float OpenScale = 0.96f;

	/** The dialog opens. None is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName OpenSound = TEXT("Sound.Open");

	/** The dialog closes: answered, cancelled or out of time. The button clicked for it adds nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName CloseSound = TEXT("Sound.Close");
};

/** A shared design for Prism Dialogs: assign it to many and edit it once. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismDialogStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismDialogLook Look;
};
