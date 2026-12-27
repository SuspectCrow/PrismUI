#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismTextStyle.generated.h"

class UMaterialInterface;
class UPrismTheme;

/** One shadow of a text, as in CSS text-shadow: its kind, where it sits, how soft it is and its colour. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTextShadow
{
	GENERATED_BODY()

	FPrismTextShadow() = default;
	FPrismTextShadow(const FVector2D& InOffset, float InBlur, const FPrismColor& InColor, float InSpread = 0.f)
		: Offset(InOffset)
		, Blur(InBlur)
		, Spread(InSpread)
		, Color(InColor)
	{
	}

	/** Off: the shadow is not drawn, but it still keeps the text's shadow layer, so it can be switched on at run time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	bool bVisible = true;

	/**
	 * Drop: under and around the letters. Inner: inside them, fading in from their edges. Long: a flat shadow stretching
	 * away from them. Every kind except a hard Drop is drawn from a texture of the letters, made again only when the
	 * text, its size or the shadow's shape changes.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	EPrismTextShadowType Type = EPrismTextShadowType::Drop;

	/** Where the shadow sits relative to the text. Inner: it shades the letters' edge on the other side (moved down, their top edge, as engraved text lit from above). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (EditCondition = "Type != EPrismTextShadowType::Long", EditConditionHides))
	FVector2D Offset = FVector2D(0.0, 2.0);

	/**
	 * How far the shadow spreads out softly, as Figma's and CSS's blur (a Gaussian blur of half this deviation). 0 is
	 * a hard edge. A blurred shadow is drawn from a blurred texture of the text; shadows of one kind with the same blur
	 * and spread share it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (ClampMin = "0", ClampMax = "64", UIMax = "24"))
	float Blur = 0.f;

	/**
	 * Grows the letters' shadow by this much before it is blurred, as a shape shadow's spread: a thicker glow, or with
	 * no blur a hard outline behind the letters. A shadow with spread is drawn from a texture, as a blurred one is.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (EditCondition = "Type == EPrismTextShadowType::Drop", EditConditionHides, ClampMin = "0", ClampMax = "64", UIMax = "16"))
	float Spread = 0.f;

	/** Long: the direction the shadow stretches in, in degrees as in CSS: 90 is right, 180 down, 135 down and right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (EditCondition = "Type == EPrismTextShadowType::Long", EditConditionHides, UIMin = "0", UIMax = "360"))
	float Angle = 135.f;

	/** Long: how far the shadow stretches from the letters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (EditCondition = "Type == EPrismTextShadowType::Long", EditConditionHides, ClampMin = "0", ClampMax = "256", UIMax = "64"))
	float Length = 24.f;

	/** Long: 0 keeps the shadow solid to its end (extruded, 3D letters); 1 fades it out completely by its end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (EditCondition = "Type == EPrismTextShadowType::Long", EditConditionHides, ClampMin = "0", ClampMax = "1"))
	float Fade = 1.f;

	/** The shadow's colour and opacity. A glow is a shadow with no offset, some blur and a light colour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	FPrismColor Color = FPrismColor(FLinearColor(0.f, 0.f, 0.f, 0.5f));
};

/** A text shadow with its colour token resolved. Only the fields its kind uses are set; the others are zero. */
struct PRISMUI_API FPrismResolvedTextShadow
{
	EPrismTextShadowType Type = EPrismTextShadowType::Drop;
	FVector2f Offset = FVector2f::ZeroVector;
	float Blur = 0.f;
	float Spread = 0.f;
	float Angle = 0.f;
	float Length = 0.f;
	float Fade = 0.f;
	FLinearColor Color = FLinearColor::Transparent;

	bool operator==(const FPrismResolvedTextShadow& Other) const
	{
		return Type == Other.Type && Offset == Other.Offset && Blur == Other.Blur && Spread == Other.Spread && Angle == Other.Angle
			&& Length == Other.Length && Fade == Other.Fade && Color == Other.Color;
	}
};

/** What is drawn besides the letters' colour: shadows under the text, and a material the letters are drawn with. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismTextEffects
{
	GENERATED_BODY()

	/**
	 * The text's shadows, the first on top (as in CSS and Figma): Drop and Long ones under the letters, Inner ones
	 * inside them. They copy the letters, not the material. A text whose list is empty has no shadow layer and costs
	 * nothing extra; to switch a shadow on at run time, keep an entry in the list with Visible off.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TArray<FPrismTextShadow> Shadows;

	/**
	 * A User Interface material the letters are drawn with: a gradient (an instance of
	 * /PrismUI/Materials/M_PrismTextGradient), an image (M_PrismTextImage) or a material of your own. Slate multiplies
	 * it by the text's colour, so use white text to show its colours as they are. Empty: the text's colour alone.
	 * A text in the Gradient colour mode is drawn with its Text Gradient instead.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TObjectPtr<UMaterialInterface> Material;

	bool HasShadowEntries() const { return Shadows.Num() > 0; }

	/** The shadows that draw something (visible, not fully transparent), in list order, tokens resolved. */
	void ResolveShadows(const UPrismTheme* Theme, TArray<FPrismResolvedTextShadow>& OutShadows) const;
};

/**
 * The design of a text: its text style token, colour, shadows and material. Assign one asset to many Prism Texts
 * (all the screen titles, say) and edit it once.
 */
UCLASS(BlueprintType)
class PRISMUI_API UPrismTextStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	/** Text style of the theme (font, size, line height, letter spacing). None leaves the text's font as it is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Body.Medium");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	EPrismTextColorMode ColorMode = EPrismTextColorMode::Theme;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (EditCondition = "ColorMode == EPrismTextColorMode::Custom", EditConditionHides))
	FPrismColor TextColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** The gradient the letters are drawn with, over the whole text box. It replaces the Material of the effects. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (EditCondition = "ColorMode == EPrismTextColorMode::Gradient", EditConditionHides))
	FPrismGradient TextGradient;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismTextEffects Effects;
};
