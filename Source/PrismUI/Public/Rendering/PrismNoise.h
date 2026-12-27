#pragma once

#include "CoreMinimal.h"

#include "PrismNoise.generated.h"

/*
 * Choices of the Prism noise material, /PrismUI/Materials/M_PrismNoise. Its Type, Worley Output and Color Mode
 * parameters show these names as a list in the material instance editor. The values must match PrismNoiseLayer and
 * PrismNoise in Plugins/PrismUI/Shaders/Private/PrismNoise.ush.
 */

UENUM()
enum class EPrismNoiseType : uint8
{
	/** Every cell its own random value: grain. Scale is grains per tile. */
	White = 0,
	/** Random values on a grid, joined by cubic curves (tricubic value noise). Soft and blobby. */
	Value = 1,
	/** Perlin gradient noise. Soft, cloud-like. */
	Perlin = 2,
	/** Simplex gradient noise on a triangle grid, fewer straight-line artefacts than Perlin. Scale is made even. */
	Simplex = 3,
	/** Distance to random points: cells, or the lines between them (Worley Output). */
	Worley = 4,
	/** Round spots of random size on random points. */
	Spots = 5
};

UENUM()
enum class EPrismNoiseWorleyOutput : uint8
{
	/** Dark at each point, lighter towards the cell's edge. */
	Cells = 0,
	/** Dark along the lines where two cells meet. */
	Edges = 1
};

UENUM()
enum class EPrismNoiseColorMode : uint8
{
	/** The noise goes from Color A (0) to Color B (1), alpha included. */
	TwoColors = 0 UMETA(DisplayName = "Two Colors"),
	/** White and black grain whose alpha grows away from the middle: lightens and darkens what is below. */
	Grain = 1
};
