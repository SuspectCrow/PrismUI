#pragma once

#include "CoreMinimal.h"

/** The kinds of paint the fill window offers. A material is an image fill whose image is one. */
enum class EPrismFillTab : uint8
{
	Solid,
	Gradient,
	Image,
	Material
};
