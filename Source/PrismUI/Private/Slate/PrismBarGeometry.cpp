#include "Slate/PrismBarGeometry.h"

namespace PrismBarGeometryPrivate
{
	/** A range thinner than this share of a segment is not drawn. */
	constexpr float MinVisibleRange = 1.e-4f;
}

bool FPrismProgressLayout::operator==(const FPrismProgressLayout& Other) const
{
	return Shape == Other.Shape
		&& Direction == Other.Direction
		&& Thickness == Other.Thickness
		&& Length == Other.Length
		&& FillPadding == Other.FillPadding
		&& Segments == Other.Segments
		&& SegmentGap == Other.SegmentGap
		&& MarqueeFraction == Other.MarqueeFraction
		&& MarqueeDuration == Other.MarqueeDuration;
}

void PrismBarGeometry::ComputePieces(const FPrismProgressLayout& Layout, FVector2f BarSize, float From, float To, const FMargin& Padding, TArray<FPrismProgressPiece, TInlineAllocator<16>>& OutPieces)
{
	OutPieces.Reset();

	const bool bVertical = Layout.IsVertical();
	// These two fill from the far end of their axis towards its origin.
	const bool bReversed = Layout.Direction == EPrismProgressDirection::RightToLeft || Layout.Direction == EPrismProgressDirection::BottomToTop;

	const float MainLength = bVertical ? BarSize.Y : BarSize.X;
	const float CrossLength = bVertical ? BarSize.X : BarSize.Y;
	const int32 NumSegments = FMath::Max(Layout.Segments, 1);
	const float Gap = NumSegments > 1 ? FMath::Max(Layout.SegmentGap, 0.f) : 0.f;
	const float SegmentLength = (MainLength - Gap * static_cast<float>(NumSegments - 1)) / static_cast<float>(NumSegments);

	const float MainPadLow = bVertical ? Padding.Top : Padding.Left;
	const float MainPadHigh = bVertical ? Padding.Bottom : Padding.Right;
	const float CrossPadLow = bVertical ? Padding.Left : Padding.Top;
	const float CrossPadHigh = bVertical ? Padding.Right : Padding.Bottom;

	const float InnerLength = SegmentLength - MainPadLow - MainPadHigh;
	const float InnerCross = CrossLength - CrossPadLow - CrossPadHigh;
	if (InnerLength <= 0.f || InnerCross <= 0.f)
	{
		return;
	}

	From = FMath::Clamp(From, 0.f, 1.f);
	To = FMath::Clamp(To, 0.f, 1.f);

	for (int32 Index = 0; Index < NumSegments; ++Index)
	{
		// The share of this segment (counted from the start side) that the range covers.
		const float Low = FMath::Clamp(From * static_cast<float>(NumSegments) - static_cast<float>(Index), 0.f, 1.f);
		const float High = FMath::Clamp(To * static_cast<float>(NumSegments) - static_cast<float>(Index), 0.f, 1.f);
		if (High - Low <= PrismBarGeometryPrivate::MinVisibleRange)
		{
			continue;
		}

		const int32 AxisIndex = bReversed ? NumSegments - 1 - Index : Index;
		const float InnerStart = static_cast<float>(AxisIndex) * (SegmentLength + Gap) + MainPadLow;
		const float PieceStart = InnerStart + (bReversed ? 1.f - High : Low) * InnerLength;
		const float PieceLength = (High - Low) * InnerLength;

		FPrismProgressPiece Piece;
		Piece.Position = bVertical ? FVector2f(CrossPadLow, PieceStart) : FVector2f(PieceStart, CrossPadLow);
		Piece.Size = bVertical ? FVector2f(InnerCross, PieceLength) : FVector2f(PieceLength, InnerCross);
		Piece.SegmentPosition = bVertical ? FVector2f(CrossPadLow, InnerStart) : FVector2f(InnerStart, CrossPadLow);
		Piece.SegmentSize = bVertical ? FVector2f(InnerCross, InnerLength) : FVector2f(InnerLength, InnerCross);
		Piece.bFull = Low <= 0.f && High >= 1.f;
		OutPieces.Add(Piece);
	}
}
