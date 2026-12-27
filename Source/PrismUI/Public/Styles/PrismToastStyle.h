#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismToastStyle.generated.h"

/** What a kind of notification looks and sounds like. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismToastKindLook
{
	GENERATED_BODY()

	FPrismToastKindLook() = default;
	FPrismToastKindLook(FName ColorToken, FName InSound)
		: Color(ColorToken)
		, Sound(InSound)
	{
	}

	/** The colour of the strip, the icon and the time bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kind")
	FPrismColor Color;

	/** An icon of the theme. None shows no icon, unless the notification has one of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kind", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName Icon;

	/** Heard when one appears. None is silent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kind", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName Sound;
};

/**
 * The design of a Prism Toast: its panel, its texts, its icon and time bar, what each kind looks like and how it comes
 * and goes. In a Blueprint made from Prism Toast it styles the parts it knows by name (see Prism Toast).
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismToastLook
{
	GENERATED_BODY()

	FPrismToastLook();

	/** The toast's panel: fills, corners, border and shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FPrismShapeAppearance Panel;

	/** Space between the panel's edge and its content. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FMargin PanelPadding = FMargin(12.f);

	/** A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FPrismSideTokens PanelPaddingTokens;

	/** Every toast is this wide, so they line up; the texts wrap inside. 0 is as wide as its content. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel", meta = (ClampMin = "0"))
	float PanelWidth = 360.f;

	/** Width of the strip in the kind's colour, along the left. 0 hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel", meta = (ClampMin = "0"))
	float StripWidth = 4.f;

	/** Text style of the title. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName TitleTypography = TEXT("Label.Large");

	/** Text style of the body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName BodyTypography = TEXT("Body.Small");

	/** Space between the title and the body. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (ClampMin = "0"))
	float TitleSpacing = 2.f;

	/** Space between the strip, the icon and the texts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Text", meta = (ClampMin = "0"))
	float ColumnSpacing = 12.f;

	/** The icon's height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icon")
	FPrismScalar IconSize = FPrismScalar(FName(TEXT("Icon.Lg")), 24.f);

	/** Thickness of the bar that runs out with the notification's time. 0 hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Bar", meta = (ClampMin = "0"))
	float TimeBarThickness = 2.f;

	/** The time bar's empty part. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Bar")
	FPrismColor TimeBarTrack = FPrismColor(FName(TEXT("Border")));

	/** Space between the texts and the time bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Bar", meta = (ClampMin = "0"))
	float TimeBarSpacing = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kinds")
	FPrismToastKindLook Info = FPrismToastKindLook(TEXT("Info"), TEXT("Sound.Notify"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kinds")
	FPrismToastKindLook Success = FPrismToastKindLook(TEXT("Success"), TEXT("Sound.Notify"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kinds")
	FPrismToastKindLook Warning = FPrismToastKindLook(TEXT("Warning"), TEXT("Sound.Notify"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Kinds")
	FPrismToastKindLook Error = FPrismToastKindLook(TEXT("Error"), TEXT("Sound.Error"));

	/** How it comes and goes: it fades while the others move to make room. 0 seconds shows and hides it at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	FPrismTransition Transition = FPrismTransition(TEXT("Duration.Slow"), 0.3f, TEXT("Easing.Standard"));

	/** How far it slides in from the edge of the screen it is nearest to. 0 only fades. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0", UIMax = "48"))
	float SlideDistance = 24.f;

	const FPrismToastKindLook& GetKind(EPrismNotificationKind Kind) const;
};

/** A shared design for Prism Toasts: give it to a Prism Toast Host or to a toast's Blueprint. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismToastStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismToastLook Look;
};
