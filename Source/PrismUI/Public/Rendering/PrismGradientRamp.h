#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UTexture2D;
struct FPrismPaint;

/**
 * Gradients drawn by a material instead of a mesh: a Prism Text's Gradient colour mode. The stops are baked into a
 * one-row texture, a ramp, that the material reads at the gradient's position (PrismTextGradientRampUV in
 * PrismText.ush). Every text with the same colours shares one ramp; a ramp lives as long as a material uses it.
 */
namespace PrismGradientRamp
{
	/**
	 * Texels in a ramp: 4 KB. Its colours are 8-bit sRGB, as a shape's vertex colours are; a hard edge between two
	 * stops at one position is softened over one texel, 1/1023 of the gradient's length.
	 */
	inline constexpr int32 Width = 1024;

	/** The material a Prism Text's letters are drawn with in its Gradient colour mode. */
	inline const TCHAR* const TextMaterialPath = TEXT("/PrismUI/Materials/M_PrismTextGradientRamp.M_PrismTextGradientRamp");

	/** A ramp's colours: Width texels, texel I at position I / (Width - 1), as the paint's stops give them. */
	PRISMUI_API void Bake(const FPrismPaint& Paint, TArray<FColor>& OutTexels);

	/**
	 * The ramp of a paint's stops and blend: the one already alive with these colours, else a new one. Game thread
	 * only (null elsewhere). Nothing here keeps it alive: whoever draws with it holds it (a material parameter does).
	 */
	PRISMUI_API UTexture2D* FindOrMake(const FPrismPaint& Paint);

	/** Gives a text gradient material (an instance of the text material) the ramp and the geometry of a paint. */
	PRISMUI_API void ApplyToTextMaterial(UMaterialInstanceDynamic& Material, const FPrismPaint& Paint);

	/**
	 * Gives a text gradient material the text's box: where a screen pixel falls in it. Box is the local position of
	 * pixel 0,0 (x, y) and the box's size (z, w); PerPixel the step in local units per pixel right (x, y) and down (z, w).
	 */
	PRISMUI_API void SetTextBox(UMaterialInstanceDynamic& Material, const FVector4f& Box, const FVector4f& PerPixel);

	/** The text material; loaded now if it is not yet. Null when it is missing (logged once). */
	PRISMUI_API UMaterialInterface* GetTextMaterial();

	/** Loads the text material at start-up, where something can be drawn, and lets it go at shutdown. */
	void LoadMaterial();
	void ReleaseMaterial();
}
