#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Layout/Margin.h"
#include "Styling/SlateBrush.h"

/**
 * Resolved shape description: plain values, no theme tokens and no UObject lookups.
 *
 * This is what the Slate layer draws. The UMG layer resolves FPrismShapeAppearance (tokens, style assets) into it,
 * and the interaction animator interpolates between two of these. Keeping it free of UObjects is what lets
 * FPrismShapePainter be used from plain Slate code.
 */

struct FPrismPaintStop
{
	float Position = 0.f;
	FLinearColor Color = FLinearColor::White;

	bool operator==(const FPrismPaintStop& Other) const { return Position == Other.Position && Color == Other.Color; }
};

/** A resolved fill: a colour, a gradient or an image. Also used for stroke colour. */
struct PRISMUI_API FPrismPaint
{
	EPrismFillType Type = EPrismFillType::Solid;

	/** Solid colour, or the tint of an Image. */
	FLinearColor Color = FLinearColor::White;

	/** Gradient stops, sorted by position. */
	TArray<FPrismPaintStop, TInlineAllocator<4>> Stops;

	/** Linear: direction (0 = up, 90 = right, 180 = down). Angular: where the sweep starts. */
	float AngleDegrees = 180.f;

	/** Radial and angular: centre and radius, normalised to the shape bounds. */
	FVector2f Center = FVector2f(0.5f, 0.5f);
	FVector2f Radius = FVector2f(0.5f, 0.5f);

	/** Blend stops in sRGB space, which is what Figma and CSS do. Off blends in linear space. */
	bool bInterpolateInSRGB = true;

	/** Image only. Shared so that copying a paint (every animated frame) does not copy the brush. */
	TSharedPtr<const FSlateBrush> Brush;
	EPrismImageFit ImageFit = EPrismImageFit::Fill;
	/** Nine Slice only: how far the frame reaches in from each side of the image, in its brush's image size. */
	FMargin Slice = FMargin(0.f);

	/** Fills only: how far in from the shape's edges the layer is drawn; below 0 it reaches past them. Strokes ignore it. */
	FMargin Padding = FMargin(0.f);

	/** Fills only: the layer's own corner radii (TL, TR, BR, BL). Without them the shape's, made smaller by the padding. */
	bool bHasCornerRadii = false;
	FVector4f CornerRadii = FVector4f(0.f, 0.f, 0.f, 0.f);

	static FPrismPaint MakeSolid(const FLinearColor& InColor);

	/** Whether a fill covers an area of its own instead of the whole shape. */
	bool HasOwnGeometry() const;

	/** False when nothing would be drawn (fully transparent). */
	bool IsVisible() const;

	/** True when every pixel of the paint is fully opaque. Images count as not opaque. */
	bool IsOpaque() const;

	/** Colour at a local position inside a shape of the given size. Images return their tint. */
	FLinearColor Evaluate(FVector2f LocalPosition, FVector2f ShapeSize) const;

	/** Colour of the gradient at T (0..1). */
	FLinearColor EvaluateStops(float T) const;

	/** Position along a linear gradient (0..1 inside the shape, unclamped outside). */
	float LinearT(FVector2f LocalPosition, FVector2f ShapeSize) const;

	/** Position along a radial gradient (0 at the centre, 1 at the radius). */
	float RadialT(FVector2f LocalPosition, FVector2f ShapeSize) const;

	/** Position along an angular gradient (0..1 clockwise from AngleDegrees). */
	float AngularT(FVector2f LocalPosition, FVector2f ShapeSize) const;

	/** The same paint with every colour's alpha multiplied. */
	FPrismPaint WithOpacity(float Opacity) const;

	/** Interpolates colours and gradient settings. Paints of different kinds switch at the halfway point. */
	static FPrismPaint Lerp(const FPrismPaint& A, const FPrismPaint& B, float Alpha);

private:
	/** Lerp of everything but padding and corners. */
	static FPrismPaint LerpLook(const FPrismPaint& A, const FPrismPaint& B, float Alpha);

public:

	bool operator==(const FPrismPaint& Other) const;
	bool operator!=(const FPrismPaint& Other) const { return !(*this == Other); }
};

struct PRISMUI_API FPrismStrokeLayer
{
	EPrismStrokeAlignment Alignment = EPrismStrokeAlignment::Inside;

	/** Thickness per side (left, top, right, bottom) in Slate units. */
	FMargin Widths = FMargin(1.f);

	/**
	 * Lengths along the stroke. A Gap of 0 is a solid stroke. Both stretch a little so that a whole number fits. Only a
	 * stroke as thick on every side can be dashed.
	 */
	float Dash = 0.f;
	float Gap = 0.f;
	/** Rounds the ends of the dashes, half the thickness past them. */
	bool bRoundCaps = false;

	FPrismPaint Paint;

	/** When set, each side uses its own colour instead of Paint. Order: left, top, right, bottom. */
	bool bPerSideColors = false;
	FLinearColor SideColors[4] = { FLinearColor::White, FLinearColor::White, FLinearColor::White, FLinearColor::White };

	bool IsVisible() const;
	/** Whether there is anything between the dashes: round caps fill a gap no wider than the stroke. */
	bool IsDashed() const;
	static FPrismStrokeLayer Lerp(const FPrismStrokeLayer& A, const FPrismStrokeLayer& B, float Alpha);
	/** The same stroke, fully transparent. Used to fade a stroke in or out. */
	FPrismStrokeLayer AsTransparent() const;

	bool operator==(const FPrismStrokeLayer& Other) const;
};

struct PRISMUI_API FPrismShadowLayer
{
	bool bInner = false;
	FVector2f Offset = FVector2f(0.f, 4.f);
	/** Blur radius as Figma and CSS define it: the gaussian's standard deviation is half of it. */
	float Blur = 8.f;
	/** Grows (drop) or shrinks (inner) the shadow's shape before it is blurred. */
	float Spread = 0.f;
	FLinearColor Color = FLinearColor(0.f, 0.f, 0.f, 0.25f);

	bool IsVisible() const { return Color.A > 0.f; }
	static FPrismShadowLayer Lerp(const FPrismShadowLayer& A, const FPrismShadowLayer& B, float Alpha);
	FPrismShadowLayer AsTransparent() const;

	bool operator==(const FPrismShadowLayer& Other) const;
};

struct PRISMUI_API FPrismShapeDesc
{
	/** Top-left, top-right, bottom-right, bottom-left: the order FSlateBrush and Figma use. */
	FVector4f CornerRadii = FVector4f(0.f, 0.f, 0.f, 0.f);

	/** Straight cuts instead of arcs. A radius is then how much of each side the cut takes. */
	bool bCutCorners = false;

	/** 0 to 1: how far the arcs ease into the sides (Figma's corner smoothing). Not used by cut corners. */
	float CornerSmoothing = 0.f;

	/** Drawn bottom to top. A colour, then a gradient overlay, then a noise texture, for example. */
	TArray<FPrismPaint, TInlineAllocator<2>> Fills;

	/** Drawn bottom to top, above the fills and inner shadows. */
	TArray<FPrismStrokeLayer, TInlineAllocator<2>> Strokes;

	/** The first shadow is on top, like the effect list in Figma. */
	TArray<FPrismShadowLayer, TInlineAllocator<2>> Shadows;

	/** Blurs what is behind the shape (Figma's "background blur"). 0 turns it off. This one is not free: see the docs. */
	float BackgroundBlur = 0.f;

	/** Multiplies the alpha of everything the shape draws (not its children). */
	float Opacity = 1.f;

	/**
	 * Off (the Figma and CSS default): a drop shadow is cut out under the shape, so a translucent fill is not darkened
	 * by its own shadow. On: the whole blurred shadow is drawn.
	 */
	bool bShadowsBehindTransparentFill = false;

	bool HasAnythingToDraw() const;

	/** True when the fills leave no pixel of the shape translucent. */
	bool HasOpaqueFill() const;

	/** How far shadows, outside strokes and fills with a negative padding reach beyond the shape bounds. */
	FMargin ComputeOverflow() const;

	/**
	 * Interpolates two descriptions. Layer lists of different lengths are handled by fading the extra layers in or
	 * out, so a hover state can add a shadow or a stroke that the normal state does not have.
	 */
	static void Lerp(const FPrismShapeDesc& A, const FPrismShapeDesc& B, float Alpha, FPrismShapeDesc& Out);

	bool operator==(const FPrismShapeDesc& Other) const;
	bool operator!=(const FPrismShapeDesc& Other) const { return !(*this == Other); }
};
