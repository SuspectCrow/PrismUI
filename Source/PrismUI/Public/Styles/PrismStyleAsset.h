#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Engine/DataAsset.h"
#include "Styles/PrismButtonSounds.h"
#include "Styles/PrismLook.h"
#include "PrismStyleAsset.generated.h"

/**
 * Base of every Prism style asset. A style is a reusable look: assign one asset to many widgets and edit it once.
 * Editing a style updates the widgets that use it right away, in the designer and in a running game.
 */
UCLASS(Abstract, BlueprintType)
class PRISMUI_API UPrismStyleAsset : public UDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent) override;
#endif
};

/** The look of a shape: fills, corner radii, strokes, shadows. Usable by any widget that draws a shape. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismShapeStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismShapeAppearance Appearance;
};

/**
 * The looks of something interactive: a resting look and what hover, press, focus, selection and the other states
 * change. Used by Prism State Shape, and so by list rows, tabs, radio entries and anything built from one.
 */
UCLASS(BlueprintType)
class PRISMUI_API UPrismInteractiveStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismInteractiveLook Look;
};

/** Everything that makes up a button's design: its looks per state, its label's text style and its measurements. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismButtonStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPrismButtonStyle();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	FPrismInteractiveLook Look;

	/**
	 * Whether the style also chooses the size: the label's text style, the icon size, the padding and the minimum height.
	 * Off: each button's own Size does, so one style serves small and large buttons.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style")
	bool bSetSize = true;

	/** Text style of the label. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Label", meta = (EditCondition = "bSetSize", GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName LabelTypography = TEXT("Label.Medium");

	/** Height of the button's leading and trailing icons. Usually an Icon.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icons", meta = (EditCondition = "bSetSize"))
	FPrismScalar IconSize = FPrismScalar(FName(TEXT("Icon.Md")), 20.f);

	/** Space between an icon and the label, in a button without a Blueprint. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Icons")
	FPrismScalar IconSpacing = FPrismScalar(8.f);

	/**
	 * The fill of a held button (Requires Hold) takes the label's colour, which follows the button's states. Off: Hold
	 * Fill Color.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hold")
	bool bHoldFillUsesContentColor = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hold", meta = (EditCondition = "!bHoldFillUsesContentColor", EditConditionHides))
	FPrismColor HoldFillColor = FPrismColor(FLinearColor::White);

	/** Share of its colour's strength the fill is drawn with. The label is drawn over it, so a strong fill hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hold", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float HoldFillOpacity = 0.25f;

	/** Whether the style also chooses the sounds. Off: each button keeps its own, so a Back button can sound like one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds")
	bool bSetSounds = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sounds", meta = (EditCondition = "bSetSounds", EditConditionHides, ShowOnlyInnerProperties))
	FPrismButtonSounds Sounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (InlineEditConditionToggle))
	bool bSetContentAlignment = false;

	/** Where the icons and the label stand in a wide button. Off: each button's own Content Alignment decides. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (EditCondition = "bSetContentAlignment"))
	EPrismContentAlignment ContentAlignment = EPrismContentAlignment::Left;

	/** Space between the button's edge and its content. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (EditCondition = "bSetSize"))
	FMargin Padding = FMargin(16.f, 0.f);

	/** A theme number token for each side of Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (EditCondition = "bSetSize"))
	FPrismSideTokens PaddingTokens;

	/** The button is at least this tall. Usually a Control.Height.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (EditCondition = "bSetSize"))
	FPrismScalar MinHeight = FPrismScalar(FName(TEXT("Control.Height.Md")), 40.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout", meta = (ClampMin = "0"))
	float MinWidth = 0.f;
};
