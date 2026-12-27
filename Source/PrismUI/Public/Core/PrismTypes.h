#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"
#include "Core/PrismCornerTokens.h"
#include "Core/PrismSideTokens.h"
#include "PrismTypes.generated.h"

class UPrismGradientPreset;
class UPrismTheme;
struct FPrismPaint;
struct FPrismShapeDesc;
struct FPrismShadowLayer;
struct FPrismStrokeLayer;

/**
 * A colour that is either a theme token or a fixed value.
 *
 * With a token set, the colour follows the theme: switch the theme and every widget using the token changes.
 * Opacity multiplies the alpha in both cases, so "Primary at 30%" needs no token of its own.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismColor
{
	GENERATED_BODY()

	FPrismColor() = default;
	FPrismColor(const FLinearColor& InValue)
		: Value(InValue)
	{
	}
	explicit FPrismColor(FName InToken, float InOpacity = 1.f)
		: Token(InToken)
		, Opacity(InOpacity)
	{
	}

	/** Theme colour token (for example Primary or Text.Primary). None uses Value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetColorTokenOptions"))
	FName Token;

	/** Used when no token is set, or when the theme does not define the token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color")
	FLinearColor Value = FLinearColor::White;

	/** Multiplies the alpha of the token or the value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Opacity = 1.f;

	FLinearColor Resolve(const UPrismTheme* Theme) const;
};

/** A number that is either a theme token (Radius.Md, Spacing.4, Border.Thin...) or a fixed value. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismScalar
{
	GENERATED_BODY()

	FPrismScalar() = default;
	FPrismScalar(float InValue)
		: Value(InValue)
	{
	}
	explicit FPrismScalar(FName InToken, float InFallback = 0.f)
		: Token(InToken)
		, Value(InFallback)
	{
	}

	/** Theme number token. None uses Value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Token;

	/** Used when no token is set, or when the theme does not define the token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Value")
	float Value = 0.f;

	float Resolve(const UPrismTheme* Theme) const;
};

/** A colour adjustment with its token resolved: plain values, ready to apply. The default changes nothing. */
struct PRISMUI_API FPrismResolvedColorAdjust
{
	/** -1..1: above 0 toward white, below 0 toward black. */
	float Brightness = 0.f;
	/** Multiplies the saturation. */
	float Saturation = 1.f;
	/** Degrees. */
	float HueShift = 0.f;
	/** Linear colour; its alpha is already folded into TintAmount. */
	FLinearColor Tint = FLinearColor::White;
	/** 0..1. */
	float TintAmount = 0.f;

	bool IsIdentity() const;

	/**
	 * Puts a later adjustment on top of this one, the way a hovered state's lands on a selected one: brightness and
	 * hue add up, saturation multiplies, and the later tint replaces this one only when it has an amount.
	 */
	void Combine(const FPrismResolvedColorAdjust& Later);

	/**
	 * The colour after hue, saturation, brightness and tint, in that order, worked out on sRGB-encoded values as
	 * Figma and CSS do. Alpha is kept. An identity adjustment returns the colour untouched; any other clamps it to 0..1.
	 */
	FLinearColor Apply(const FLinearColor& Color) const;
};

/**
 * Changes the colours a shape already has instead of naming new ones: lighter, darker, greyer, another hue, or
 * mixed toward a colour. A state such as Hovered can then say "a little lighter" and work on any colour.
 * The default changes nothing.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismColorAdjust
{
	GENERATED_BODY()

	/**
	 * -1 to 1: above 0 mixes toward white, below 0 toward black. A theme number token lets each theme pick the
	 * direction, so one style can lighten on a dark theme and darken on a light one.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Adjust")
	FPrismScalar Brightness;

	/** Multiplies the saturation: 1 keeps it, 0 is grey, above 1 is more vivid. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Adjust", meta = (ClampMin = "0", UIMin = "0", UIMax = "2"))
	float Saturation = 1.f;

	/** Degrees around the colour wheel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Adjust", meta = (UIMin = "-180", UIMax = "180"))
	float HueShift = 0.f;

	/** Colour mixed in last, by Tint Amount. Its opacity scales the amount. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Adjust")
	FPrismColor Tint;

	/** 0 to 1: how far the colour moves toward the tint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Color Adjust", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float TintAmount = 0.f;

	FPrismResolvedColorAdjust Resolve(const UPrismTheme* Theme) const;
};

/** Corner radii. A corner takes its own token, else the token for all four, else its value. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismCornerRadius
{
	GENERATED_BODY()

	FPrismCornerRadius() = default;
	FPrismCornerRadius(float Uniform)
		: Radii(Uniform, Uniform, Uniform, Uniform)
	{
	}
	explicit FPrismCornerRadius(FName InToken)
		: Token(InToken)
	{
	}

	/** Theme number token applied to all four corners (for example Radius.Md). None uses Radii. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corner Radius", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Token;

	/** Top-left, top-right, bottom-right, bottom-left. A radius larger than the shape allows is reduced to fit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corner Radius", meta = (DisplayName = "Radii (TL, TR, BR, BL)"))
	FVector4 Radii = FVector4(0.0, 0.0, 0.0, 0.0);

	/** A token for one corner only. It comes before Token and Radii; None leaves the corner to them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Corner Radius")
	FPrismCornerTokens CornerTokens;

	/** Clockwise from the top left. */
	FVector4f Resolve(const UPrismTheme* Theme) const;
};

/** Space on each side. A side takes its own token, else the token for all four, else its value. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismPadding
{
	GENERATED_BODY()

	FPrismPadding() = default;
	FPrismPadding(float Uniform)
		: Values(Uniform)
	{
	}
	explicit FPrismPadding(FName InToken)
		: Token(InToken)
	{
	}

	/** Theme number token applied to all four sides (for example Spacing.1). None uses Values. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Padding", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetNumberTokenOptions"))
	FName Token;

	/** Left, top, right, bottom, in pixels. A value below 0 reaches out past that side instead of in from it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Padding")
	FMargin Values = FMargin(0.f);

	/** A token for one side only. It comes before Token and Values; None leaves the side to them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Padding")
	FPrismSideTokens SideTokens;

	/** The four sides. */
	FMargin Resolve(const UPrismTheme* Theme) const;
};

USTRUCT(BlueprintType)
struct PRISMUI_API FPrismGradientStop
{
	GENERATED_BODY()

	FPrismGradientStop() = default;
	FPrismGradientStop(float InPosition, const FPrismColor& InColor)
		: Position(InPosition)
		, Color(InColor)
	{
	}

	/** 0 is the start of the gradient, 1 the end. A stop below 0 or above 1 lies outside the shape, which shows only a part of the blend. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient", meta = (UIMin = "-1", UIMax = "2"))
	float Position = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient")
	FPrismColor Color;
};

/** One fill layer of a shape: a colour, a gradient or an image. Also used as the colour of a stroke. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismFill
{
	GENERATED_BODY()

	FPrismFill() = default;
	FPrismFill(const FPrismColor& InColor)
		: Color(InColor)
	{
	}

	static FPrismFill MakeLinearGradient(float AngleDegrees, const FPrismColor& From, const FPrismColor& To);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	bool bVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	EPrismFillType Type = EPrismFillType::Solid;

	/** The fill colour, or the tint of an image. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::Solid || Type == EPrismFillType::Image", EditConditionHides))
	FPrismColor Color;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient", EditConditionHides))
	TArray<FPrismGradientStop> Stops;

	/** Shared colours: when set, its stops and blend are drawn instead of the ones here. Type and angle stay this fill's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient", EditConditionHides))
	TObjectPtr<UPrismGradientPreset> Preset;

	/**
	 * A gradient of the theme (for example Gradient.Hero), drawn instead of the preset and the stops here. A theme that does
	 * not have it leaves them. Type and angle stay this fill's.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetGradientTokenOptions", EditCondition = "Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient", EditConditionHides))
	FName GradientToken;

	/** Linear: the direction (0 = up, 90 = right, 180 = down, as in CSS). Angular: where the sweep starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::LinearGradient || Type == EPrismFillType::AngularGradient", EditConditionHides, UIMin = "0", UIMax = "360"))
	float Angle = 180.f;

	/** Centre of a radial or angular gradient: 0,0 is the top-left of the shape, 1,1 the bottom-right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient", EditConditionHides))
	FVector2D Center = FVector2D(0.5, 0.5);

	/** Radius of a radial gradient as a share of the shape's width and height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::RadialGradient", EditConditionHides))
	FVector2D Radius = FVector2D(0.5, 0.5);

	/** On: blend gradient colours the way Figma and CSS do (in sRGB). Off: blend in linear light. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", AdvancedDisplay, meta = (EditCondition = "Type == EPrismFillType::LinearGradient || Type == EPrismFillType::RadialGradient || Type == EPrismFillType::AngularGradient", EditConditionHides))
	bool bBlendLikeFigma = true;

	/** A texture or a UI material. It is clipped to the shape, rounded corners included. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::Image", EditConditionHides))
	FSlateBrush Image;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::Image", EditConditionHides))
	EPrismImageFit ImageFit = EPrismImageFit::Fill;

	/**
	 * How far the image's frame reaches in from each side, in the units of the image's Image Size. The four corners between
	 * these lines keep their size; a shape too small for them makes all four smaller alike.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "Type == EPrismFillType::Image && ImageFit == EPrismImageFit::NineSlice", EditConditionHides))
	FMargin Slice = FMargin(16.f);

	/** Multiplies the alpha of the whole layer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Opacity = 1.f;

	/**
	 * Draws this layer that far in from the shape's edges, so it covers less than the whole shape: an inner bar in a
	 * frame, an inset highlight. Gradients and images span the smaller area. Values below 0 draw it past the edges, for a
	 * marker that sticks out or a second plate behind the first; it takes no room from the layout. A stroke's colour
	 * ignores it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill")
	FPrismPadding Padding;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (InlineEditConditionToggle))
	bool bOverrideCornerRadius = false;

	/**
	 * This layer's own corners. Off: the shape's corners, made smaller by the padding so the gap along the edge stays
	 * even. A stroke's colour ignores it.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fill", meta = (EditCondition = "bOverrideCornerRadius"))
	FPrismCornerRadius CornerRadius;

	/** Resolves tokens into a paint. Returns false when the layer is hidden. */
	bool Resolve(const UPrismTheme* Theme, FPrismPaint& OutPaint) const;
};

/**
 * A gradient by itself, for what is not a shape: a Prism Text's letters in its Gradient colour mode. The same stops,
 * blend and geometry as a shape's gradient fill, laid over the text's whole box.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismGradient
{
	GENERATED_BODY()

	/** Black to white. */
	FPrismGradient();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient")
	EPrismGradientType Type = EPrismGradientType::Linear;

	/** The colours, each a theme token or a value, and where they sit: 0 is the start of the gradient, 1 the end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient")
	TArray<FPrismGradientStop> Stops;

	/** Shared colours: when set, its stops and blend are drawn instead of the ones here. Type and angle stay this gradient's. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient")
	TObjectPtr<UPrismGradientPreset> Preset;

	/**
	 * A gradient of the theme (for example Gradient.Hero), drawn instead of the preset and the stops here. A theme that does
	 * not have it leaves them. Type and angle stay this gradient's.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetGradientTokenOptions"))
	FName GradientToken;

	/** Linear: the direction (0 = up, 90 = right, 180 = down, as in CSS). Angular: where the sweep starts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient", meta = (EditCondition = "Type != EPrismGradientType::Radial", EditConditionHides, UIMin = "0", UIMax = "360"))
	float Angle = 180.f;

	/** Centre of a radial or angular gradient: 0,0 is the top-left of the box, 1,1 the bottom-right. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient", meta = (EditCondition = "Type != EPrismGradientType::Linear", EditConditionHides))
	FVector2D Center = FVector2D(0.5, 0.5);

	/** Radius of a radial gradient as a share of the box's width and height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient", meta = (EditCondition = "Type == EPrismGradientType::Radial", EditConditionHides))
	FVector2D Radius = FVector2D(0.5, 0.5);

	/** On: blend the colours the way Figma and CSS do (in sRGB). Off: blend in linear light. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gradient", AdvancedDisplay)
	bool bBlendLikeFigma = true;

	/** Resolves tokens into a paint of the matching gradient fill type. Returns false when there are no stops. */
	bool Resolve(const UPrismTheme* Theme, FPrismPaint& OutPaint) const;
};

/** One stroke of a shape. A shape can have several, each with its own alignment, thickness and colour. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismStroke
{
	GENERATED_BODY()

	FPrismStroke() = default;
	FPrismStroke(const FPrismColor& InColor, float InWidth, EPrismStrokeAlignment InAlignment = EPrismStrokeAlignment::Inside)
		: Alignment(InAlignment)
		, Width(InWidth)
		, Paint(InColor)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke")
	bool bVisible = true;

	/** Inside, centred on, or outside the shape's edge. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke")
	EPrismStrokeAlignment Alignment = EPrismStrokeAlignment::Inside;

	/** Thickness of every side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "!bPerSideWidth", HideEditConditionToggle))
	FPrismScalar Width = FPrismScalar(1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (InlineEditConditionToggle))
	bool bPerSideWidth = false;

	/** Thickness of each side. A side with 0 is not drawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "bPerSideWidth", HideEditConditionToggle))
	FMargin SideWidths = FMargin(1.f);

	/** A theme number token for a side (for example Border.Thick), used instead of its number in Side Widths. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "bPerSideWidth", HideEditConditionToggle))
	FPrismSideTokens SideWidthTokens;

	/** Breaks the stroke into dashes. Only for a stroke with one Width for all sides. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "!bPerSideWidth", HideEditConditionToggle))
	bool bDashed = false;

	/** Length of a dash. 0 with Round Caps gives dots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "bDashed && !bPerSideWidth", EditConditionHides, ClampMin = "0", UIMax = "32"))
	float Dash = 8.f;

	/** Length of the space between two dashes. Dash and Gap stretch a little together, so that a whole number fits. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "bDashed && !bPerSideWidth", EditConditionHides, ClampMin = "0", UIMax = "32"))
	float Gap = 6.f;

	/** Rounds the ends of the dashes. As in Figma the rounding lies past the dash, so it takes one Width of each gap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "bDashed && !bPerSideWidth", EditConditionHides))
	bool bRoundCaps = false;

	/** Colour or gradient of the stroke. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (EditCondition = "!bPerSideColor", HideEditConditionToggle))
	FPrismFill Paint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (InlineEditConditionToggle))
	bool bPerSideColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke|Per Side Color", meta = (EditCondition = "bPerSideColor", HideEditConditionToggle))
	FPrismColor LeftColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke|Per Side Color", meta = (EditCondition = "bPerSideColor", HideEditConditionToggle))
	FPrismColor TopColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke|Per Side Color", meta = (EditCondition = "bPerSideColor", HideEditConditionToggle))
	FPrismColor RightColor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke|Per Side Color", meta = (EditCondition = "bPerSideColor", HideEditConditionToggle))
	FPrismColor BottomColor;

	/** Multiplies the alpha of the whole stroke. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stroke", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Opacity = 1.f;

	bool Resolve(const UPrismTheme* Theme, FPrismStrokeLayer& OutStroke) const;
};

/** One shadow of a shape. The values mean what they mean in Figma and in CSS box-shadow. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismShadow
{
	GENERATED_BODY()

	FPrismShadow() = default;
	FPrismShadow(EPrismShadowType InType, FVector2D InOffset, float InBlur, float InSpread, const FPrismColor& InColor)
		: Type(InType)
		, Offset(InOffset)
		, Blur(InBlur)
		, Spread(InSpread)
		, Color(InColor)
	{
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	bool bVisible = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	EPrismShadowType Type = EPrismShadowType::Drop;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	FVector2D Offset = FVector2D(0.0, 4.0);

	/** Blur radius. 0 gives a hard-edged shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (ClampMin = "0", UIMax = "64"))
	float Blur = 8.f;

	/** Grows the shadow (drop) or thickens it (inner) before it is blurred. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow", meta = (UIMin = "-16", UIMax = "32"))
	float Spread = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shadow")
	FPrismColor Color = FPrismColor(FLinearColor(0.f, 0.f, 0.f, 0.25f));

	bool Resolve(const UPrismTheme* Theme, FPrismShadowLayer& OutShadow) const;
};

/**
 * Everything a shape draws: fills, corner radii, strokes, shadows and background blur.
 *
 * This is the one visual description shared by every Prism widget. A button background, a progress track, an input
 * frame and a card are all this struct, drawn by the same renderer.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismShapeAppearance
{
	GENERATED_BODY()

	/** Fill layers, bottom to top. Several layers stack: a colour, a gradient overlay, a noise texture. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	TArray<FPrismFill> Fills;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	FPrismCornerRadius CornerRadius;

	/** The outline of all four corners. A corner with radius 0 is square whatever this says. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	EPrismCornerShape CornerShape = EPrismCornerShape::Round;

	/**
	 * How far the corners ease into the sides: 0 is a circle's arc, 0.6 what Figma calls iOS. A side too short for it gets
	 * less, so a full radius stays a half circle.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (EditCondition = "CornerShape == EPrismCornerShape::Smooth", EditConditionHides, ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float CornerSmoothing = 0.6f;

	/** Strokes, bottom to top. Each has its own alignment, thickness, colour and opacity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	TArray<FPrismStroke> Strokes;

	/** Shadow preset from the theme (for example Shadow.Md). Its layers are drawn under the Shadows listed below. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetShadowTokenOptions"))
	FName ShadowPreset;

	/** Drop and inner shadows. The first one is on top, as in Figma. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance")
	TArray<FPrismShadow> Shadows;

	/**
	 * Blurs whatever is behind the shape (Figma's background blur), following the corner radii. 0 turns it off.
	 * Each blurred shape costs an extra pass over its area: use it for a few panels, not for list rows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (ClampMin = "0", UIMax = "64"))
	float BackgroundBlur = 0.f;

	/** Multiplies the alpha of everything the shape draws. Children are not affected. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "1"))
	float Opacity = 1.f;

	/**
	 * Changes the colours of the fills and strokes: lighter, darker, greyer, another hue or toward a tint. Shadows
	 * and the content's colour are left alone, and an image fill changes only its tint, not the texture's own colours.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", AdvancedDisplay)
	FPrismColorAdjust ColorAdjust;

	/** Off: a drop shadow is cut out under the shape (the Figma and CSS default). On: it shows through translucent fills. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Appearance", AdvancedDisplay)
	bool bShowShadowBehindTransparentAreas = false;

	static FPrismShapeAppearance MakeSolid(const FPrismColor& Color, const FPrismCornerRadius& InCornerRadius = FPrismCornerRadius());

	/**
	 * Resolves every token against the theme. Theme may be null (tokens then fall back to their values).
	 * Image fills are copied into the result, but the textures they point at are kept alive only by this struct:
	 * whoever draws the result must keep this struct (or the asset holding it) alive.
	 */
	void Resolve(const UPrismTheme* Theme, FPrismShapeDesc& OutDesc) const;

	/** The same, with the adjustments of a widget's active states put on top of this appearance's own Color Adjust. */
	void Resolve(const UPrismTheme* Theme, const FPrismResolvedColorAdjust& StateAdjust, FPrismShapeDesc& OutDesc) const;
};

/**
 * Size limits built into Prism widgets, so a Size Box wrapper is not needed for them.
 * They shape the size the widget asks for; like a Size Box, a Fill slot can still give it more room.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSizeConstraints
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideWidth = false;

	/** Fixed width, ignoring the content's width. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideWidth", ClampMin = "0"))
	float Width = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideHeight = false;

	/** Fixed height, ignoring the content's height. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideHeight", ClampMin = "0"))
	float Height = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideMinWidth = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideMinWidth", ClampMin = "0"))
	float MinWidth = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideMinHeight = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideMinHeight", ClampMin = "0"))
	float MinHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideMaxWidth = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideMaxWidth", ClampMin = "0"))
	float MaxWidth = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideMaxHeight = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideMaxHeight", ClampMin = "0"))
	float MaxHeight = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (InlineEditConditionToggle))
	bool bOverrideAspectRatio = false;

	/** Width divided by height (1.78 for 16:9). The side that is not fixed follows the other one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "bOverrideAspectRatio", ClampMin = "0.01"))
	float AspectRatio = 1.f;

	bool HasAny() const
	{
		return bOverrideWidth || bOverrideHeight || bOverrideMinWidth || bOverrideMinHeight || bOverrideMaxWidth || bOverrideMaxHeight || bOverrideAspectRatio;
	}

	/** The size to ask for, given the size the content wants. */
	FVector2D Apply(FVector2D ContentSize) const;

	bool operator==(const FPrismSizeConstraints& Other) const;
	bool operator!=(const FPrismSizeConstraints& Other) const { return !(*this == Other); }
};
