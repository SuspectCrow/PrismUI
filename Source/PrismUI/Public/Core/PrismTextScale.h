#pragma once

#include "CoreMinimal.h"

/**
 * Text size: a choice of the player for whom the texts are too small or too large.
 *
 * One multiplier for the whole game, the console variable Prism.TextScale, applied where a theme's text style becomes a
 * font. So every text in a text style follows it; icons, spacing and a text with a font of its own do not. A settings screen
 * can set it without knowing Prism UI. A change is told to every Prism widget the way a theme switch is.
 */
namespace PrismTextScale
{
	/** Past these the default widgets no longer fit their texts. */
	inline constexpr float Min = 0.5f;
	inline constexpr float Max = 2.f;

	/** 1 is the theme's own size. Always within Min and Max. */
	PRISMUI_API float Get();
	PRISMUI_API void Set(float Scale);
}
