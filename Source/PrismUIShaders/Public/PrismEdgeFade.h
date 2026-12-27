#pragma once

#include "CoreMinimal.h"
#include "Layout/SlateRect.h"

class FSlateWindowElementList;

/**
 * Fades what is drawn in a strip out to what was behind it, whatever that is: a colour, a picture, the game.
 *
 * Paint it in two parts with the content between them. The first keeps a copy of the strip before the content is drawn,
 * the second puts that copy back over the content, all of it at the strip's outer edge and none at its inner one. It
 * needs no render target of its own, so it works inside a Retainer Box and in the designer.
 */
class PRISMUISHADERS_API FPrismEdgeFade
{
public:
	/** A strip in the window's pixels, as Slate's paint geometry gives them. */
	struct FStrip
	{
		/** The outer edge's two ends, then the inner edge's in the same order. */
		FVector2f OuterStart = FVector2f::ZeroVector;
		FVector2f OuterEnd = FVector2f::ZeroVector;
		FVector2f InnerStart = FVector2f::ZeroVector;
		FVector2f InnerEnd = FVector2f::ZeroVector;
		/** 1 hides the content fully at the outer edge, 0 leaves it as it is. */
		float Strength = 1.f;
		/** The engine does not clip custom drawing, so this does: nothing outside it changes. */
		FSlateRect Clip;
	};

	FPrismEdgeFade();

	/** Call before the content is painted, on a layer below it. */
	void PaintBehind(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FStrip& Strip);

	/** Call after the content is painted, on a layer above it, with the same strip. */
	void PaintOver(FSlateWindowElementList& OutDrawElements, int32 LayerId, const FStrip& Strip);

	/** What the strip hides at a point between its outer edge (0) and its inner one (1). The shader's rule, for tests. */
	static float ComputeHidden(float Position, float Strength) { return FMath::Clamp(1.f - Position, 0.f, 1.f) * Strength; }

private:
	class FBehind;
	class FOver;
	struct FCopy;

	/** The copy of the ground, passed from one part to the other. Only the render thread looks inside. */
	TSharedPtr<FCopy, ESPMode::ThreadSafe> Copy;
	/** What the last paint put into Slate's element list, which holds them weakly. A cached frame draws them again. */
	TSharedPtr<FBehind, ESPMode::ThreadSafe> Behind;
	TSharedPtr<FOver, ESPMode::ThreadSafe> Over;
};
