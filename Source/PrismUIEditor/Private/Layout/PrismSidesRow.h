#pragma once

#include "CoreMinimal.h"
#include "Widgets/SWidget.h"

class FPrismSides;

enum class EPrismSidesLook : uint8
{
	/** A padding: closed, one control for left and right and one for top and bottom. */
	Sides,
	/** Corner radii: closed, one control for all four. */
	Corners
};

/** The controls of a padding or of corner radii in a Details row. A button at the end opens the four. */
namespace PrismSidesRow
{
	/** The row's value: as few controls as the closed row needs, one for all four while it is open. */
	TSharedRef<SWidget> MakeHeader(const TSharedRef<FPrismSides>& Sides, EPrismSidesLook Look, TFunction<bool()> IsOpen, TFunction<void()> Toggle);

	/** One control for these sides, without an icon. */
	TSharedRef<SWidget> MakeOne(const TSharedRef<FPrismSides>& Sides, uint8 Mask, const FText& Name, TOptional<float> Min);

	/** The four on their own, two in a line; corners stand where they are on the shape. Min: for sides that cannot go below 0. */
	TSharedRef<SWidget> MakeFour(const TSharedRef<FPrismSides>& Sides, EPrismSidesLook Look, TOptional<float> Min = {});
}
