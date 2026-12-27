#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"

class IPropertyHandle;

/** Which sides a stroke is on. In the order of the menu and of PrismEditorStyle::StrokeSides. */
enum class EPrismStrokeSides : uint8
{
	All,
	Left,
	Top,
	Right,
	Bottom,
	/** Each side has a width of its own. */
	Custom
};

/** Turns a stroke's width for all sides, or for each of them, into one choice. */
namespace PrismStrokeSides
{
	/** A stroke with a width on one side alone is on that side. */
	EPrismStrokeSides Get(const FPrismStroke& Stroke);

	/** The width, or its token, moves along to the sides chosen. */
	void Set(FPrismStroke& Stroke, EPrismStrokeSides Sides);

	/** Unset while the selected objects differ. */
	TOptional<EPrismStrokeSides> Read(const IPropertyHandle& Stroke);
	/** One undo step. */
	void Write(const TSharedRef<IPropertyHandle>& Stroke, EPrismStrokeSides Sides);
}
