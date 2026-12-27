#pragma once

#include "CoreMinimal.h"
#include "Engine/TextureDefines.h"

class UMaterialInterface;
class UTexture2D;
struct FPrismPaint;

DECLARE_LOG_CATEGORY_EXTERN(LogPrismUIEditor, Log, All);

/**
 * Draws a User Interface material once into a texture, the way an Image draws it. A pattern that never changes then
 * costs one texture read instead of the material's work every frame. Used by the Content Browser's
 * "Bake to Prism Texture" menu. Gradients are drawn on the CPU, as shapes draw them, for the gradient window's
 * "Bake to Texture".
 */
namespace PrismTextureBaker
{
	/** Sizes the menu offers, in pixels per side. */
	inline constexpr int32 MenuSizes[] = { 128, 256, 512, 1024 };

	/** Largest side a bake accepts. */
	inline constexpr int32 MaxSize = 4096;

	/**
	 * Draws Material over a Size x Size square and returns its pixels row by row from the top, sRGB with straight
	 * alpha, as a texture stores them. UV 0..1 covers the square. False, with the reason, when the material is not a
	 * User Interface material or this process cannot draw (-nullrhi, a commandlet).
	 */
	bool BakePixels(UMaterialInterface* Material, int32 Size, TArray<FColor>& OutPixels, FString& OutError);

	/** Texture name for a material: its name without M_ or MI_, with T_ in front and the size behind. */
	FString MakeTextureName(const UMaterialInterface& Material, int32 Size);

	/**
	 * Makes a new, unsaved texture asset from the pixels in Folder (a long package path): a UI texture without mips,
	 * uncompressed, with this addressing on both axes (patterns repeat, gradients clamp). A taken name gets _2, _3 and so
	 * on; an existing asset is never changed.
	 */
	UTexture2D* CreateTexture(const TArray<FColor>& Pixels, int32 Size, const FString& Folder, const FString& Name, FString& OutError,
		TextureAddress Address = TA_Wrap);

	/**
	 * Bakes each material into a new texture in the material's folder, with a cancellable progress dialog and a
	 * notification that counts what was made, skipped and failed. Selects the new textures in the Content Browser.
	 */
	TArray<UTexture2D*> BakeToTextures(const TArray<UMaterialInterface*>& Materials, int32 Size);

	/**
	 * Draws a gradient over a Size x Size square as a shape of that size draws it (type, angle, centre, radius), row by
	 * row from the top, sRGB with straight alpha.
	 */
	void BakeGradientPixels(const FPrismPaint& Paint, int32 Size, TArray<FColor>& OutPixels);

	/**
	 * Bakes a gradient into a new, unsaved texture in Folder, clamped at its edges, with a notification, and selects it in
	 * the Content Browser. Null when it cannot be made; the notification and the log say why.
	 */
	UTexture2D* BakeGradientToTexture(const FPrismPaint& Paint, int32 Size, const FString& Folder, const FString& Name);
}
