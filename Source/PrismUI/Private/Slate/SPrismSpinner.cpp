#include "Slate/SPrismSpinner.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/PrismShapeDesc.h"

namespace PrismSpinnerPrivate
{
	/** The longest straight piece of a curve, in local units: short enough to read as round at any size. */
	constexpr float MaxSegmentLength = 2.f;
	/** The ring and the outline start at the top, like a clock hand. */
	constexpr float StartAngle = -UE_HALF_PI;
	constexpr float MinPeriod = 0.1f;
	constexpr float MinArcShare = 0.01f;
	constexpr float MaxArcShare = 0.95f;
	constexpr float MinFixedArcShare = 0.05f;
	/** The track's line is rebuilt when the pixel size changes by more than this share (a hover scale is not one). */
	constexpr float EdgeRebuildTolerance = 0.1f;

	/** Each dot starts its rise this share of a round after the one before it, with three dots. */
	constexpr float DotStagger = 1.f / 7.f;
	/** The share of a round a dot spends rising and falling; it rests for the rest. */
	constexpr float DotActiveShare = 0.6f;
	/** Bounce: how high a dot jumps, in dot sizes. */
	constexpr float BounceHeight = 0.75f;
	constexpr float BounceRestOpacity = 0.45f;
	constexpr float FadeRestOpacity = 0.25f;
	constexpr float FadeRestScale = 0.8f;
	/** Pieces around a ring or an outline keep at least this share of their room free, so they never touch. */
	constexpr float PieceRoomShare = 0.95f;
	/** A wave or an arc is cut into straight pieces no longer than this and no more than this many. */
	constexpr int32 MaxBarPoints = 256;

	int32 DotCount(const FPrismSpinnerParams& Params)
	{
		return FMath::Clamp(Params.DotCount, SPrismSpinner::MinDotCount, SPrismSpinner::MaxDotCount);
	}

	int32 ArcCount(const FPrismSpinnerParams& Params)
	{
		return FMath::Clamp(Params.ArcCount, 1, SPrismSpinner::MaxArcCount);
	}

	FVector2f DotsSize(const FPrismSpinnerParams& Params)
	{
		const float Dot = FMath::Max(Params.DotSize, 0.f);
		const float Gap = FMath::Max(Params.DotGap, 0.f);
		const float Lift = Params.DotMotion == EPrismDotsMotion::Bounce ? BounceHeight : 0.f;
		const int32 Count = DotCount(Params);
		return FVector2f(Dot * Count + Gap * (Count - 1), Dot * (1.f + Lift));
	}

	/** How far a bar's line leaves its middle: up and down for a wave, one way for an arc. */
	float BarCurveHeight(const FPrismSpinnerParams& Params)
	{
		switch (Params.BarShape)
		{
		case EPrismBarShape::Wave:
			return 2.f * FMath::Max(Params.WaveHeight, 0.f);
		case EPrismBarShape::Arc:
			return FMath::Abs(Params.Bend);
		default:
			return 0.f;
		}
	}

	/** The size a path spinner asks for. */
	FVector2f PathSize(const FPrismSpinnerParams& Params)
	{
		switch (Params.Kind)
		{
		case EPrismSpinnerKind::Outline:
			return FVector2f(FMath::Max(Params.Size, 0.f), FMath::Max(Params.Height, 0.f));
		case EPrismSpinnerKind::Bar:
			return FVector2f(FMath::Max(Params.BarLength, 0.f), FMath::Max(Params.Thickness, 0.f) + BarCurveHeight(Params));
		default:
			return FVector2f(FMath::Max(Params.Size, 0.f));
		}
	}

	/**
	 * A bar's line from Left to Right, Height tall from its highest point to its lowest (Bar Curve Height, held to the
	 * room): straight, a wave of Wave Count waves whose ends stay on the middle, or an arc whose middle is Height above
	 * its ends (below, with a negative Bend), centred in the room.
	 */
	void MakeBarPath(PrismPath::FPath& Out, const FPrismSpinnerParams& Params, FVector2f Left, FVector2f Right, float Height)
	{
		const float Length = Right.X - Left.X;
		if (Params.BarShape == EPrismBarShape::Straight || Height <= 0.f || Length <= 0.f)
		{
			PrismPath::MakeLine(Out, Left, Right);
			return;
		}
		Out.Reset();
		const int32 Segments = FMath::Clamp(FMath::CeilToInt32(Length / MaxSegmentLength), 2, MaxBarPoints - 1);
		const float Amplitude = Height * 0.5f;
		const float Waves = FMath::Max(Params.WaveCount, 0.f);
			// Up is negative y. The arc's middle rises by Height (or dips, with a negative Bend).
		const float Rise = Params.BarShape == EPrismBarShape::Arc ? FMath::Sign(Params.Bend) * Height : 0.f;
		const float ArcOffset = Rise * 0.5f;
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Along = static_cast<float>(Index) / Segments;
			float Y = 0.f;
			if (Params.BarShape == EPrismBarShape::Wave)
			{
				Y = -Amplitude * FMath::Sin(UE_TWO_PI * Waves * Along);
			}
			else
			{
				// A parabola through both ends, highest at the middle.
				Y = ArcOffset - Rise * 4.f * Along * (1.f - Along);
			}
			Out.Points.Add(FVector2f(FMath::Lerp(Left.X, Right.X, Along), Left.Y + Y));
		}
		Out.Finish(false);
	}

	/** Smooth from 0 to 1 and back to rest at both ends. */
	float Ease(float X)
	{
		return 0.5f - 0.5f * FMath::Cos(UE_PI * FMath::Clamp(X, 0.f, 1.f));
	}
}

float FPrismSpinnerParams::GetPeriod() const
{
	return FMath::Max(Kind == EPrismSpinnerKind::Dots ? CycleTime : RevolutionTime, PrismSpinnerPrivate::MinPeriod);
}

float FPrismSpinnerParams::GetGrowPeriod() const
{
	return FMath::Max(GrowCycleTime, PrismSpinnerPrivate::MinPeriod);
}

bool FPrismSpinnerParams::operator==(const FPrismSpinnerParams& Other) const
{
	return Kind == Other.Kind
		&& Size == Other.Size
		&& Height == Other.Height
		&& BarLength == Other.BarLength
		&& BarShape == Other.BarShape
		&& WaveHeight == Other.WaveHeight
		&& WaveCount == Other.WaveCount
		&& Bend == Other.Bend
		&& Color == Other.Color
		&& TrackColor == Other.TrackColor
		&& bUseContentColor == Other.bUseContentColor
		&& Thickness == Other.Thickness
		&& OutlineShape == Other.OutlineShape
		&& CornerRadius == Other.CornerRadius
		&& Sides == Other.Sides
		&& Rotation == Other.Rotation
		&& ArcLength == Other.ArcLength
		&& ArcCount == Other.ArcCount
		&& ArcGap == Other.ArcGap
		&& ArcMotion == Other.ArcMotion
		&& MinArcLength == Other.MinArcLength
		&& GrowCycleTime == Other.GrowCycleTime
		&& bRoundCaps == Other.bRoundCaps
		&& RevolutionTime == Other.RevolutionTime
		&& DotCount == Other.DotCount
		&& DotSize == Other.DotSize
		&& DotGap == Other.DotGap
		&& DotMotion == Other.DotMotion
		&& CycleTime == Other.CycleTime;
}

FPrismDotPose FPrismDotPose::Compute(EPrismDotsMotion Motion, float Phase, int32 Index, int32 Count)
{
	using namespace PrismSpinnerPrivate;

	// However many dots, the last starts where the third of three does, so a round is one wave and still rests.
	const int32 Dots = FMath::Clamp(Count, SPrismSpinner::MinDotCount, SPrismSpinner::MaxDotCount);
	const float Stagger = DotStagger * 2.f / (Dots - 1);
	const float Local = FMath::Frac(Phase - Index * Stagger);
	// Up and down again in one smooth arch, then rest.
	const float Rise = Local < DotActiveShare ? FMath::Sin(UE_PI * Local / DotActiveShare) : 0.f;

	FPrismDotPose Pose;
	if (Motion == EPrismDotsMotion::Fade)
	{
		Pose.Scale = FMath::Lerp(FadeRestScale, 1.f, Rise);
		Pose.Opacity = FMath::Lerp(FadeRestOpacity, 1.f, Rise);
	}
	else
	{
		Pose.Lift = BounceHeight * Rise;
		Pose.Opacity = FMath::Lerp(BounceRestOpacity, 1.f, Rise);
	}
	return Pose;
}

FPrismArcSpan FPrismArcSpan::Compute(const FPrismSpinnerParams& Params, float Phase, double GrowCycles, int32 Piece)
{
	using namespace PrismSpinnerPrivate;

	const int32 Pieces = ArcCount(Params);
	const bool bBar = Params.Kind == EPrismSpinnerKind::Bar;
	// Around a closed path each piece has its share of the lap and never fills it; along a bar they queue.
	const float MaxLongest = bBar ? MaxArcShare : FMath::Min(MaxArcShare, PieceRoomShare / Pieces);
	const float Longest = FMath::Clamp(Params.ArcLength, FMath::Min(MinFixedArcShare, MaxLongest), MaxLongest);
	float Length = Longest;
	// How far the tail has moved on through growing, as a share of the path; wrapped, it stays precise forever.
	double TailShift = 0.0;
	if (Params.ArcMotion == EPrismArcMotion::Grow)
	{
		const float Shortest = FMath::Clamp(Params.MinArcLength, MinArcShare, Longest);
		const float Range = Longest - Shortest;
		const double Rounds = FMath::Max(GrowCycles, 0.0);
		const double Whole = FMath::FloorToDouble(Rounds);
		const float Round = static_cast<float>(Rounds - Whole);
		TailShift = FMath::Fmod(Whole * Range, 1.0);
		if (Round < 0.5f)
		{
			// Growing: the tail stays.
			Length = Shortest + Range * Ease(Round * 2.f);
		}
		else
		{
			// Shrinking: the head stays, so the tail moves on by what the piece loses.
			Length = Longest - Range * Ease(Round * 2.f - 1.f);
			TailShift += Longest - Length;
		}
	}

	FPrismArcSpan Span;
	Span.Length = Length;
	const int32 Index = FMath::Clamp(Piece, 0, Pieces - 1);
	if (bBar)
	{
		// The first head enters at the bar's start and the last tail leaves past its end within one crossing; each
		// piece follows the one before at its longest plus the gap, so growing pieces never overlap.
		const float Spacing = Longest + FMath::Max(Params.ArcGap, 0.f);
		const float Train = Longest + Spacing * (Pieces - 1);
		const float Head = FMath::Clamp(Phase, 0.f, 1.f) * (1.f + Train) - Spacing * Index;
		Span.Start = Head - Length;
	}
	else
	{
		const double Offset = static_cast<double>(Index) / Pieces;
		Span.Start = static_cast<float>(FMath::Fmod(static_cast<double>(Phase) + TailShift + Offset, 1.0));
	}
	return Span;
}

void SPrismSpinner::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	for (FPrismShapePainter& Painter : DotPainters)
	{
		// The dots move by fractions of a pixel; snapping them to whole pixels would make the motion step.
		Painter.SetPixelSnapping(false);
	}
}

void SPrismSpinner::SetParams(const FPrismSpinnerParams& InParams)
{
	if (Params == InParams)
	{
		return;
	}
	Params = InParams;

	FPrismShapeDesc Dot;
	const float Radius = FMath::Max(Params.DotSize, 0.f) * 0.5f;
	Dot.CornerRadii = FVector4f(Radius, Radius, Radius, Radius);
	Dot.Fills.Add(FPrismPaint::MakeSolid(FLinearColor::White));
	for (FPrismShapePainter& Painter : DotPainters)
	{
		Painter.SetShape(Dot);
	}
	bPathDirty = true;
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismSpinner::SetTiming(float InShowDelay, float InMinShowTime)
{
	Gate.ShowDelay = FMath::Max(InShowDelay, 0.f);
	Gate.MinShowTime = FMath::Max(InMinShowTime, 0.f);
}

void SPrismSpinner::SetKeepSpaceWhenStopped(bool bInKeepSpace)
{
	if (bKeepSpaceWhenStopped != bInKeepSpace)
	{
		bKeepSpaceWhenStopped = bInKeepSpace;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismSpinner::SetActive(bool bInActive)
{
	if (Gate.SetBusy(bInActive, Clock))
	{
		HandleShownChanged();
	}
	UpdateTimer();
}

void SPrismSpinner::SetActiveImmediate(bool bInActive)
{
	const bool bWasShown = Gate.IsShown();
	const FPrismBusyGate Timing = Gate;
	Gate.Reset();
	Gate.ShowDelay = 0.f;
	Gate.MinShowTime = 0.f;
	Gate.SetBusy(bInActive, Clock);
	// Back to the real timing, so the next Set Active waits and lingers as designed.
	Gate.ShowDelay = Timing.ShowDelay;
	Gate.MinShowTime = Timing.MinShowTime;
	if (bWasShown != Gate.IsShown())
	{
		HandleShownChanged();
	}
	UpdateTimer();
}

void SPrismSpinner::AdvanceTime(float DeltaTime)
{
	DeltaTime = FMath::Max(DeltaTime, 0.f);
	Clock += DeltaTime;
	// It starts turning from the top when it appears, not part-way through the frame that showed it.
	const bool bWasShown = Gate.IsShown();
	if (Gate.Update(Clock))
	{
		HandleShownChanged();
	}
	if (bWasShown && Gate.IsShown())
	{
		Phase = FMath::Fmod(Phase + DeltaTime / Params.GetPeriod(), 1.f);
		GrowCycles += DeltaTime / Params.GetGrowPeriod();
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismSpinner::HandleShownChanged()
{
	Invalidate(bKeepSpaceWhenStopped ? EInvalidateWidgetReason::Paint : EInvalidateWidgetReason::Layout);
}

void SPrismSpinner::UpdateTimer()
{
	if (IsAnimating() && !Timer.IsValid())
	{
		Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismSpinner::HandleTimer));
	}
}

EActiveTimerReturnType SPrismSpinner::HandleTimer(double CurrentTime, float DeltaTime)
{
	AdvanceTime(DeltaTime);
	if (IsAnimating())
	{
		return EActiveTimerReturnType::Continue;
	}
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}

float SPrismSpinner::GetLineWidth(FVector2f RoomSize) const
{
	const FVector2f Shape = FVector2f::Min(PrismSpinnerPrivate::PathSize(Params), RoomSize);
	const float Thickness = FMath::Max(Params.Thickness, 0.f);
	// A bar's line is the bar; a ring's or an outline's line fits inside the shape.
	return Params.Kind == EPrismSpinnerKind::Bar ? FMath::Min(Thickness, Shape.Y) : FMath::Min(Thickness, FMath::Min(Shape.X, Shape.Y) * 0.5f);
}

void SPrismSpinner::BuildPath(FVector2f RoomSize, PrismPath::FPath& OutPath) const
{
	using namespace PrismSpinnerPrivate;

	// The shape keeps its own size, in the middle of whatever room it was given, and never spills out of it.
	const FVector2f Shape = FVector2f::Min(PathSize(Params), RoomSize);
	const FVector2f Center = RoomSize * 0.5f;
	const float Line = GetLineWidth(RoomSize);
	// The path runs along the middle of the line, so the line's outer edge touches the shape's edge.
	const FVector2f Box = FVector2f::Max(Shape - FVector2f(Line), FVector2f::ZeroVector);

	switch (Params.Kind)
	{
	case EPrismSpinnerKind::Outline:
	{
		// The corner radius is the line's outer edge, as in a CSS border; the path's corners are inside it.
		const float PathRadius = FMath::Max(Params.CornerRadius - Line * 0.5f, 0.f);
		TArray<FVector2f, TInlineAllocator<12>> Corners;
		if (Params.OutlineShape == EPrismOutlineShape::Polygon)
		{
			TArray<FVector2f> PolygonCorners;
			PrismPath::MakePolygonCorners(PolygonCorners, Center, Box, Params.Sides, Params.Rotation);
			Corners.Append(PolygonCorners);
		}
		else
		{
			// From the top right, so the path starts half way along the top, like the ring.
			const FVector2f Half = Box * 0.5f;
			Corners.Add(Center + FVector2f(Half.X, -Half.Y));
			Corners.Add(Center + FVector2f(Half.X, Half.Y));
			Corners.Add(Center + FVector2f(-Half.X, Half.Y));
			Corners.Add(Center + FVector2f(-Half.X, -Half.Y));
		}
		PrismPath::MakeRoundedPolygon(OutPath, Corners, PathRadius, MaxSegmentLength);
		break;
	}
	case EPrismSpinnerKind::Bar:
	{
		// Round ends reach half a line past the path's ends, so the path stops short of the bar's ends by that much.
		const float Inset = Params.bRoundCaps ? Line * 0.5f : 0.f;
		const float HalfLength = FMath::Max(Shape.X * 0.5f - Inset, 0.f);
		// A wave or an arc takes the room above and below the line, as far as it fits.
		const float CurveHeight = FMath::Min(BarCurveHeight(Params), FMath::Max(Shape.Y - Line, 0.f));
		MakeBarPath(OutPath, Params, Center - FVector2f(HalfLength, 0.f), Center + FVector2f(HalfLength, 0.f), CurveHeight);
		break;
	}
	default:
		PrismPath::MakeCircle(OutPath, Center, FMath::Min(Box.X, Box.Y) * 0.5f, StartAngle, MaxSegmentLength);
		break;
	}
}

int32 SPrismSpinner::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (!Gate.IsShown())
	{
		return LayerId;
	}

	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	FLinearColor Color = Params.Color;
	FLinearColor TrackColor = Params.TrackColor;
	if (Params.bUseContentColor)
	{
		Color = InWidgetStyle.GetForegroundColor();
		TrackColor = FLinearColor(Color.R, Color.G, Color.B, Color.A * Params.TrackColor.A);
	}
	if (Params.Kind == EPrismSpinnerKind::Dots)
	{
		return PaintDots(AllottedGeometry, OutDrawElements, LayerId, Color * Tint);
	}
	return PaintPath(AllottedGeometry, OutDrawElements, LayerId, Color * Tint, TrackColor * Tint);
}

int32 SPrismSpinner::PaintPath(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FLinearColor& Color, const FLinearColor& TrackColor) const
{
	using namespace PrismSpinnerPrivate;

	const FVector2f RoomSize = AllottedGeometry.GetLocalSize();
	const float Line = GetLineWidth(RoomSize);
	float M00, M01, M10, M11;
	AllottedGeometry.GetAccumulatedRenderTransform().GetMatrix().GetMatrix(M00, M01, M10, M11);
	const float PixelScale = FMath::Sqrt(FMath::Abs(M00 * M11 - M01 * M10));
	if (Line <= 0.f || PixelScale <= UE_SMALL_NUMBER)
	{
		return LayerId;
	}
	// One device pixel in local units: the width of the line's soft edge.
	const float EdgeWidth = 1.f / PixelScale;

	if (bPathDirty || !PathRoomSize.Equals(RoomSize, 0.01f))
	{
		BuildPath(RoomSize, Path);
		PathRoomSize = RoomSize;
		bPathDirty = false;
		TrackEdgeWidth = 0.f;
	}
	if (Path.Length <= 0.f)
	{
		return LayerId;
	}

	const bool bTrack = TrackColor.A > 0.f;
	if (bTrack)
	{
		if (TrackEdgeWidth <= 0.f || FMath::Abs(EdgeWidth / TrackEdgeWidth - 1.f) > EdgeRebuildTolerance)
		{
			// One closed line around a ring or an outline, so there is no seam where two ends would overlap.
			TrackMesh.Reset();
			PrismPath::Stroke(Path.Points, Path.bClosed, Line, EdgeWidth, Params.bRoundCaps, TrackMesh);
			TrackEdgeWidth = EdgeWidth;
		}
	}

	PieceMesh.Reset();
	const int32 Pieces = ArcCount(Params);
	for (int32 Piece = 0; Piece < Pieces; ++Piece)
	{
		const FPrismArcSpan Span = FPrismArcSpan::Compute(Params, Phase, GrowCycles, Piece);
		PrismPath::ExtractSubPath(Path, Span.Start * Path.Length, Span.Length * Path.Length, PiecePoints);
		PrismPath::Stroke(PiecePoints, false, Line, EdgeWidth, Params.bRoundCaps, PieceMesh);
	}
	PaintMeshes(bTrack ? &TrackMesh : nullptr, TrackColor, PieceMesh, Color, AllottedGeometry, OutDrawElements, LayerId);
	return LayerId;
}

void SPrismSpinner::PaintMeshes(const PrismPath::FStrokeMesh* Track, const FLinearColor& TrackColor, const PrismPath::FStrokeMesh& Piece, const FLinearColor& Color, const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	const int32 NumTrack = Track ? Track->NumVertices() : 0;
	const int32 NumPiece = Color.A > 0.f ? Piece.NumVertices() : 0;
	if (NumTrack + NumPiece == 0)
	{
		return;
	}
	const FSlateRenderTransform& Transform = AllottedGeometry.GetAccumulatedRenderTransform();
	ScratchVertices.SetNumUninitialized(NumTrack + NumPiece, EAllowShrinking::No);
	ScratchIndices.Reset();

	// Both meshes are white lines varying only in coverage, and an FColor's alpha is linear: each colour is converted to
	// sRGB once and only the alpha changes per vertex.
	const auto Append = [this, &Transform](const PrismPath::FStrokeMesh& Mesh, const FLinearColor& MeshColor, int32 First)
	{
		const FColor Base = FLinearColor(MeshColor.R, MeshColor.G, MeshColor.B, 1.f).ToFColorSRGB();
		for (int32 Index = 0; Index < Mesh.NumVertices(); ++Index)
		{
			FSlateVertex& Vertex = ScratchVertices[First + Index];
			Vertex.TexCoords[0] = 0.f;
			Vertex.TexCoords[1] = 0.f;
			Vertex.TexCoords[2] = 1.f;
			Vertex.TexCoords[3] = 1.f;
			Vertex.MaterialTexCoords = FVector2f::ZeroVector;
			Vertex.Position = Transform.TransformPoint(Mesh.Positions[Index]);
			Vertex.Color = Base;
			Vertex.Color.A = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Mesh.Alphas[Index] * MeshColor.A * 255.f), 0, 255));
			Vertex.SecondaryColor = FColor(0, 0, 0, 0);
			Vertex.PixelSize[0] = 0;
			Vertex.PixelSize[1] = 0;
		}
		for (const uint32 Index : Mesh.Indices)
		{
			ScratchIndices.Add(static_cast<SlateIndex>(First + Index));
		}
	};
	if (NumTrack > 0)
	{
		Append(*Track, TrackColor, 0);
	}
	if (NumPiece > 0)
	{
		// After the track's triangles, so within the one draw call the pieces are blended over it.
		Append(Piece, Color, NumTrack);
	}
	// One element for the track and every piece: Slate never merges custom-verts elements, so each is a draw call.
	// An invalid handle draws with the white texture, which is what untextured geometry wants.
	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, FSlateResourceHandle(), ScratchVertices, ScratchIndices, nullptr, 0, 0, ESlateDrawEffect::None);
}

int32 SPrismSpinner::PaintDots(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FLinearColor& Color) const
{
	using namespace PrismSpinnerPrivate;

	const float Dot = FMath::Max(Params.DotSize, 0.f);
	if (Dot <= 0.f)
	{
		return LayerId;
	}
	// The row sits in the middle of the room it was given; bouncing dots rise from its bottom.
	const FVector2f Row = DotsSize(Params);
	const FVector2f Origin = (AllottedGeometry.GetLocalSize() - Row) * 0.5f;
	const float Step = Dot + FMath::Max(Params.DotGap, 0.f);
	const FVector2f DotSize(Dot, Dot);
	const FVector2f InvSize(1.f / Dot, 1.f / Dot);

	// Every dot goes into one element, written as the shape painter writes it, so it looks the same and is one draw
	// call instead of one per dot: Slate never merges custom-verts elements.
	ScratchVertices.Reset();
	ScratchIndices.Reset();
	const int32 Count = DotCount(Params);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FPrismDotPose Pose = FPrismDotPose::Compute(Params.DotMotion, Phase, Index, Count);
		// Grows around its own centre.
		const FVector2f Position = Origin + FVector2f(Index * Step, Row.Y - Dot - Pose.Lift * Dot) + FVector2f(Dot * (1.f - Pose.Scale) * 0.5f);
		const FGeometry DotGeometry = AllottedGeometry.MakeChild(DotSize, FSlateLayoutTransform(Pose.Scale, Position));
		const FLinearColor DotColor(Color.R, Color.G, Color.B, Color.A * Pose.Opacity);
		if (DotColor.A <= 0.f)
		{
			continue;
		}

		const FSlateRenderTransform Transform = DotGeometry.GetAccumulatedRenderTransform();
		float M00, M01, M10, M11;
		Transform.GetMatrix().GetMatrix(M00, M01, M10, M11);
		const float PixelScale = FMath::Sqrt(FMath::Abs(M00 * M11 - M01 * M10));
		if (PixelScale <= UE_SMALL_NUMBER)
		{
			continue;
		}
		// Each dot keeps its own painter, so dots of different sizes do not rebuild one shared mesh in turn.
		const TConstArrayView<FPrismMeshSection> Sections = DotPainters[Index].GetMesh(DotSize, PixelScale).GetSections();
		if (Sections.Num() != 1 || Sections[0].Brush.IsValid())
		{
			// A white round dot is one untextured section; anything else is drawn by the painter on its own.
			DotPainters[Index].Paint(OutDrawElements, LayerId, DotGeometry, DotColor, ESlateDrawEffect::None);
			continue;
		}
		const FPrismMeshSection& Section = Sections[0];
		const uint16 PixelSizeX = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt32(Dot * PixelScale), 0, 65535));
		const int32 First = ScratchVertices.Num();
		for (const FPrismMeshVertex& Source : Section.Vertices)
		{
			FSlateVertex& Target = ScratchVertices[ScratchVertices.AddUninitialized()];
			Target.TexCoords[0] = Source.UV.X;
			Target.TexCoords[1] = Source.UV.Y;
			Target.TexCoords[2] = 1.f;
			Target.TexCoords[3] = 1.f;
			Target.MaterialTexCoords = Source.Position * InvSize;
			Target.Position = TransformPoint(Transform, Source.Position);
			// Slate vertex colours are sRGB encoded; the vertex shader decodes them.
			Target.Color = (Source.Color * DotColor).ToFColorSRGB();
			Target.SecondaryColor = FColor(0, 0, 0, 0);
			Target.PixelSize[0] = PixelSizeX;
			Target.PixelSize[1] = PixelSizeX;
		}
		for (const SlateIndex VertexIndex : Section.Indices)
		{
			ScratchIndices.Add(static_cast<SlateIndex>(First + VertexIndex));
		}
	}
	if (ScratchIndices.Num() > 0)
	{
		FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, FSlateResourceHandle(), ScratchVertices, ScratchIndices, nullptr, 0, 0, ESlateDrawEffect::None);
	}
	return LayerId;
}

FVector2D SPrismSpinner::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	if (!bKeepSpaceWhenStopped && !Gate.IsShown())
	{
		return FVector2D::ZeroVector;
	}
	if (Params.Kind == EPrismSpinnerKind::Dots)
	{
		return FVector2D(PrismSpinnerPrivate::DotsSize(Params));
	}
	return FVector2D(PrismSpinnerPrivate::PathSize(Params));
}
