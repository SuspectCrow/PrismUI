#pragma once

#include "CoreMinimal.h"
#include "Misc/Attribute.h"
#include "Widgets/SWidget.h"

class FPrismTokenField;
class USoundBase;

/** The pieces the rows of tokens are put together from. */
namespace PrismTokenParts
{
	/** Shown beside a token the theme does not have. */
	FText GetMissingText();

	/** A rounded square of a colour, over a checkerboard where it is see-through. */
	TSharedRef<SWidget> MakeSwatch(TAttribute<FLinearColor> Color, float Size);

	/** Plays a sound in the editor. */
	TSharedRef<SWidget> MakePlayButton(TFunction<TSoftObjectPtr<USoundBase>()> GetSound);

	/**
	 * The purple chip: the token's name and its value in the theme, amber when the theme lacks it. A click opens the picker,
	 * Alt and a click detach the token.
	 * Without a token it is an empty box that asks for one.
	 */
	TSharedRef<SWidget> MakeChip(const TSharedRef<FPrismTokenField>& Field);

	/** The empty diamond that binds a token. Without Shows it is there while the field has none. */
	TSharedRef<SWidget> MakeBindButton(const TSharedRef<FPrismTokenField>& Field, TFunction<bool()> Shows = nullptr);

	/**
	 * A whole row: the chip, then an empty diamond that binds a token while there is none. Manual, when given, is the
	 * value typed by hand and stands in the chip's place while there is no token. Always is shown after both. OnSwatch: what a
	 * click on the chip's colour does instead of opening the picker; gets the row, for its window.
	 */
	TSharedRef<SWidget> MakeRow(const TSharedRef<FPrismTokenField>& Field, TSharedPtr<SWidget> Manual = nullptr, TSharedPtr<SWidget> Always = nullptr,
		TFunction<void(const TSharedRef<SWidget>&)> OnSwatch = nullptr);
}
