#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismSectionStyle.generated.h"

/**
 * The design of a Prism Section: its background, the spacing around and between its parts and its texts. In a
 * Blueprint made from Prism Section it styles the parts it knows by name (see Prism Section).
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSectionLook
{
	GENERATED_BODY()

	FPrismSectionLook();

	/**
	 * The background behind the title, description and content. While the section is the active one (the one being
	 * read in its Prism Scroll Box) it shows the Selected state's look; the other states are not used.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FPrismInteractiveLook Background;

	/** Space between the background's edge and what is inside it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FMargin Padding = FMargin(16.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Background")
	FPrismSideTokens PaddingTokens;

	/** Text style of the title. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName TitleTypography = TEXT("Heading.Small");

	/** Text style of the description. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName DescriptionTypography = TEXT("Body.Small");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text")
	FPrismColor DescriptionColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** Space between the title and the description. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacing", meta = (ClampMin = "0"))
	float DescriptionSpacing = 4.f;

	/** Space between the title (or description) and the content. None when the section shows no title or description. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spacing", meta = (ClampMin = "0"))
	float ContentSpacing = 12.f;

	/** The ground of a Collapsible section's header, behind the title and the description: it is what is clicked and focused. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapsible")
	FPrismInteractiveLook Header;

	/**
	 * How far the header's ground reaches past the texts, into the section's Padding. The texts stay where they are, in
	 * line with the content and with sections that do not close.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapsible")
	FMargin HeaderOutset = FMargin(8.f, 4.f);

	/** A theme number token for each side of Header Outset. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapsible")
	FPrismSideTokens HeaderOutsetTokens;

	/** Space between the texts and the arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapsible", meta = (ClampMin = "0"))
	float ArrowSpacing = 8.f;

	/** How the content opens and closes. 0 seconds jumps. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapsible")
	FPrismTransition ExpandTransition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));

	/** Played when the player opens or closes the section. None is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collapsible", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName ToggleSound = TEXT("Sound.Toggle");
};

/** A shared design for Prism Sections: assign it to many and edit it once. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismSectionStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismSectionLook Look;
};
