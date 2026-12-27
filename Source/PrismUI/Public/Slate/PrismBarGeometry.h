#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Layout/Margin.h"

/** Measurements of a bar (Prism Progress Bar, Prism Layered Bar), resolved to plain values. */
struct FPrismProgressLayout
{
	EPrismProgressShape Shape = EPrismProgressShape::Bar;
	EPrismProgressDirection Direction = EPrismProgressDirection::LeftToRight;

	/** Size across the bar. The bar is drawn this thick even when its slot gives it more room. */
	float Thickness = 8.f;

	/** Size along the bar that the widget asks for. A Fill slot stretches it. For a ring its diameter. */
	float Length = 200.f;

	/** Space between the track's edge and the fill. */
	FMargin FillPadding = FMargin(0.f);

	/** Number of equal pieces the bar is cut into. 1 is a plain bar. */
	int32 Segments = 1;
	float SegmentGap = 4.f;

	/** Indeterminate mode: the moving piece's share of the bar, and seconds for one trip from end to end. */
	float MarqueeFraction = 0.3f;
	float MarqueeDuration = 1.2f;

	bool IsVertical() const { return Direction == EPrismProgressDirection::BottomToTop || Direction == EPrismProgressDirection::TopToBottom; }
	bool operator==(const FPrismProgressLayout& Other) const;
};

/** One piece to draw, in the bar's local space. */
struct FPrismProgressPiece
{
	FVector2f Position = FVector2f::ZeroVector;
	FVector2f Size = FVector2f::ZeroVector;

	/** The whole segment this piece is part of (padding applied): where a shape clipped to the piece is drawn. */
	FVector2f SegmentPosition = FVector2f::ZeroVector;
	FVector2f SegmentSize = FVector2f::ZeroVector;

	/** False when the piece is a cut segment: its size differs from the full ones. */
	bool bFull = true;
};

namespace PrismBarGeometry
{
	/**
	 * The pieces a range of the bar (0..1 from the start side) is drawn as, for a bar of the given size.
	 * Padding is applied inside each segment. A range that covers a segment only partly gives a cut piece.
	 */
	PRISMUI_API void ComputePieces(const FPrismProgressLayout& Layout, FVector2f BarSize, float From, float To, const FMargin& Padding, TArray<FPrismProgressPiece, TInlineAllocator<16>>& OutPieces);
}
