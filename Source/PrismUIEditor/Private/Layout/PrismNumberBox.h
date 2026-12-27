#pragma once

#include "CoreMinimal.h"
#include "Misc/Attribute.h"
#include "Widgets/SWidget.h"

class IPropertyHandle;

/** What a number box shows and writes. */
struct FPrismNumberBoxArgs
{
	/** Before the number, inside the box: an icon or a letter. Dragging it changes the number. */
	TSharedPtr<SWidget> Lead;
	/** After the number, inside the box. */
	TSharedPtr<SWidget> Trail;
	TAttribute<TOptional<float>> Value;
	/** Faint, in the number's place while there is none. */
	TAttribute<FText> Hint;
	FText Tooltip;
	TOptional<float> Min;
	/** Around the values of one drag. */
	TFunction<void()> Begin;
	TFunction<void()> End;
	/** Called only with a number that differs from the one shown. */
	TFunction<void(float)> Set;
};

/** The box of a number typed by hand: type, do sums, or drag. */
namespace PrismNumberBox
{
	TSharedRef<SWidget> Make(FPrismNumberBoxArgs&& Args);

	/** A float or double property. Unset while the selected objects have different numbers. */
	TOptional<float> Read(const IPropertyHandle& Handle);
}
