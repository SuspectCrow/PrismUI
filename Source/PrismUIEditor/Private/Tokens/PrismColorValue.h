#pragma once

#include "CoreMinimal.h"
#include "Misc/Attribute.h"

class IPropertyHandle;
class SWidget;

struct FPrismColorBoxArgs
{
	/** Unset while there are several. */
	TAttribute<TOptional<FLinearColor>> Color;
	/** Called with a typed colour that differs from the one shown. */
	TFunction<void(const FLinearColor&)> Set;
	/** Opens the colour picker; gets the swatch, for its window. */
	TFunction<void(const TSharedRef<SWidget>&)> Pick;
};

/** The editor's full colour picker, for a colour that is no property. */
struct FPrismColorPickerArgs
{
	FLinearColor Color = FLinearColor::White;
	bool bAlpha = true;
	/** Around the colours of one drag in it. */
	TFunction<void()> Begin;
	TFunction<void()> End;
	/** Cancel gives the first colour back. */
	TFunction<void(const FLinearColor&)> Set;
};

/** Of a value where 1 is 100%. */
struct FPrismPercentBoxArgs
{
	TAttribute<TOptional<float>> Value;
	FText Tooltip;
	/** Off: past 0% and 100% too. */
	bool bClamped = true;
	/** Around the values of one drag. */
	TFunction<void()> Begin;
	TFunction<void()> End;
	/** Called only with a value that differs from the one shown. */
	TFunction<void(float)> Set;
};

/** Editors for a colour typed by hand. */
namespace PrismColorValue
{
	/** A swatch that opens the colour picker, and the colour's hex as Figma shows it. Color is a linear colour property. */
	TSharedRef<SWidget> MakeColorBox(const TSharedRef<IPropertyHandle>& Color);
	/** The same with something else for a click on the swatch. */
	TSharedRef<SWidget> MakeColorBox(const TSharedRef<IPropertyHandle>& Color, TFunction<void(const TSharedRef<SWidget>&)> Pick);

	TSharedRef<SWidget> MakeColorBox(FPrismColorBoxArgs&& Args);

	void OpenPicker(FPrismColorPickerArgs&& Args, const TSharedRef<SWidget>& Parent);

	/** A 0 to 1 property shown as 0% to 100%, dragged or typed. */
	TSharedRef<SWidget> MakePercentBox(const TSharedRef<IPropertyHandle>& Value);
	TSharedRef<SWidget> MakePercentBox(FPrismPercentBoxArgs&& Args);
}
