#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"

/**
 * Stop list edits of the gradient window that need no Details panel: duplicating a stop, and stops as clipboard text,
 * so stops copied in one gradient window (a preset, a fill, a text gradient) paste into another, even after it closed.
 */
namespace PrismGradientStopEdits
{
	/** What a strip has to show: 0 to 1, and as far beyond as there are stops. */
	FFloatInterval GetShownRange(TConstArrayView<FPrismGradientStop> Stops);

	/**
	 * Puts a copy of the stop at Index right after it in the list, halfway to the next stop along the gradient (to the
	 * previous one when nothing follows it), so the copy shows and can be dragged at once. False for a wrong index.
	 */
	bool Duplicate(TArray<FPrismGradientStop>& Stops, int32 Index);
	/** Duplicate for each of Indices (any order); every copy goes below its own original. False when none was valid. */
	bool DuplicateEach(TArray<FPrismGradientStop>& Stops, TConstArrayView<int32> Indices);
	/** Removes the stops at Indices (any order). Changes nothing and returns false when that would leave no stop. */
	bool RemoveEach(TArray<FPrismGradientStop>& Stops, TConstArrayView<int32> Indices);

	/** Turns the gradient round: what was at the end is at the start. */
	void Reverse(TArray<FPrismGradientStop>& Stops);
	/** Puts the stops in the order of their positions; those at one position keep theirs. The result holds each stop's new index at its old one. */
	TArray<int32> Sort(TArray<FPrismGradientStop>& Stops);

	/** The rows selected in a stop list: a click selects one, Shift+click the range from the last click, Ctrl+click adds or removes one. */
	struct FSelection
	{
		/** Ascending, no repeats. */
		TArray<int32> Indices;
		/** Where a Shift+click range starts. */
		int32 Anchor = INDEX_NONE;

		void Click(int32 Index, bool bShift, bool bControl);
		bool Contains(int32 Index) const { return Indices.Contains(Index); }
		void Clear();
	};

	/** Stops as text: a header line, then one exported stop per line. */
	FString ToText(TConstArrayView<FPrismGradientStop> Stops);
	/** Stops from ToText's text. False, and nothing in OutStops, for any other text. */
	bool FromText(const FString& Text, TArray<FPrismGradientStop>& OutStops);

	void CopyToClipboard(TConstArrayView<FPrismGradientStop> Stops);
	/** The stops on the clipboard; false when it holds something else. */
	bool ReadClipboard(TArray<FPrismGradientStop>& OutStops);
}
