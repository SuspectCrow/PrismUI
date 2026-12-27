#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"

/** One layer's rule, resolved to plain values: what Prism Layered Bar needs to place the layer on the bar. */
struct FPrismBarLayerRule
{
	EPrismBarLayerKind Kind = EPrismBarLayerKind::Fill;

	/** Index of the target layer in the same list. INDEX_NONE for Fill and Cap, or when the name matched nothing. */
	int32 Target = INDEX_NONE;

	EPrismBarAttachSide Side = EPrismBarAttachSide::Inward;

	bool operator==(const FPrismBarLayerRule& Other) const { return Kind == Other.Kind && Target == Other.Target && Side == Other.Side; }
};

/** A layer's range on the bar, as shares of its length (0..1 from the start side). Empty when To <= From. */
struct FPrismBarRange
{
	float From = 0.f;
	float To = 0.f;

	bool IsEmpty() const { return To <= From; }
};

namespace PrismLayeredBarRanges
{
	/**
	 * Where each layer is drawn, from its value. Values are shares of the bar's maximum: a Fill's end, an Attached
	 * layer's length, a Cap's length, a Trail's current end. Rules for a layer's range:
	 * - Caps stack from the end of the bar in list order; together they set the limit no Fill or Attached layer passes.
	 * - Fill: 0 to its value, stopped at the limit.
	 * - Attached: inward it covers the last part of its target, never past the target's start; outward it starts at
	 *   the target's end and stops at the limit. Its target must be a Fill or an Attached layer earlier in the list.
	 * - Trail: from its target's end to its own end, empty while the target reaches past it. Stopped at the limit.
	 *   Its target is a Fill or an Attached layer anywhere in the list (a trail is usually drawn under its target).
	 * A layer whose target is missing or not allowed gets an empty range.
	 */
	PRISMUI_API void Compute(TConstArrayView<FPrismBarLayerRule> Rules, TConstArrayView<float> Values, TArray<FPrismBarRange, TInlineAllocator<8>>& OutRanges);
}
