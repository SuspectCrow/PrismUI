#include "Slate/PrismProgressRing.h"

#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/PrismPath.h"

namespace PrismProgressRingPrivate
{
	/** How far a side of the drawn polygon may lie from the true circle, in device pixels. */
	constexpr float MaxCircleError = 0.1f;
	constexpr int32 MinClosedSides = 24;
	constexpr int32 MaxSides = 512;
	/** A gradient is evaluated at least this often around the ring. */
	constexpr float MaxGradientStep = UE_TWO_PI / 64.f;
	/** Vertices for each step along a line, across it: clear, full, full, clear. PrismPath::Stroke has the same rows. */
	constexpr int32 PerRow = 4;
	/** The length of a line that is only its two round ends. */
	constexpr float DotLength = 0.01f;
	/** Keeps the first and the last colour of a gradient on their own side of the place where it starts again. */
	constexpr float SeamStep = 1.e-3f;
	/** Same as the shape painter: a hover animation's small change of scale does not rebuild the geometry. */
	constexpr float ScaleRebuildTolerance = 0.1f;

	FVector2f PointAt(float Center, float Radius, float Angle)
	{
		return FVector2f(Center + Radius * FMath::Sin(Angle), Center - Radius * FMath::Cos(Angle));
	}

	bool IsGradient(const FPrismPaint& Paint)
	{
		return Paint.Type != EPrismFillType::Solid && Paint.Type != EPrismFillType::Image;
	}

	/** Round or flat ends, whichever is nearer to the shape's corners. */
	bool HasRoundEnds(const FPrismShapeDesc& Desc, float Width)
	{
		const FVector4f& Radii = Desc.CornerRadii;
		return FMath::Max(FMath::Max(Radii.X, Radii.Y), FMath::Max(Radii.Z, Radii.W)) >= Width * 0.25f;
	}

	/** An arc whose ends point at the ring's centre, or a closed one: a row of four vertices for each angle, then the soft ends. */
	void AddFlatArc(const FPrismRingArc& Arc, TConstArrayView<float> Angles, float Turn, float Center, float EdgeWidth, PrismPath::FStrokeMesh& Out)
	{
		const float HalfEdge = EdgeWidth * 0.5f;
		const float Outer = Arc.Radius + Arc.Width * 0.5f;
		const float Inner = Arc.Radius - Arc.Width * 0.5f;
		const float Soft = FMath::Min(HalfEdge, Arc.Width * 0.5f);
		// A line thinner than a pixel is fainter instead.
		const float Coverage = FMath::Min(Arc.Width / EdgeWidth, 1.f);
		// A line that reaches the centre has no inner edge there: a pie.
		const bool bPie = Inner <= HalfEdge;
		const float Radii[PerRow] = { Outer + HalfEdge, Outer - Soft, bPie ? 0.f : Inner + Soft, bPie ? 0.f : Inner - HalfEdge };
		const float Alphas[PerRow] = { 0.f, Coverage, Coverage, bPie ? Coverage : 0.f };

		const int32 Last = Angles.Num() - 1;
		// Full coverage stops half a soft edge before an end and is gone half of one after it. Near the centre there is less
		// room than that: moved further, the row would cross the next one and cover a strip twice.
		const float HalfStep = FMath::Abs(Arc.Sweep) / static_cast<float>(Last) * 0.5f;
		const auto AddRow = [&](float Angle, float Along, bool bClear)
		{
			const FVector2f Tangent(FMath::Cos(Angle), FMath::Sin(Angle));
			for (int32 Rail = 0; Rail < PerRow; ++Rail)
			{
				Out.Positions.Add(PointAt(Center, Radii[Rail], Angle) + Tangent * (Along * FMath::Min(HalfEdge, FMath::Max(Radii[Rail], 0.f) * HalfStep)));
				Out.Alphas.Add(bClear ? 0.f : Alphas[Rail]);
			}
		};
		const auto Connect = [&Out](int32 RowA, int32 RowB)
		{
			for (int32 Rail = 0; Rail + 1 < PerRow; ++Rail)
			{
				const uint32 A = RowA * PerRow + Rail;
				const uint32 B = RowB * PerRow + Rail;
				Out.Indices.Append({ A, B, B + 1, A, B + 1, A + 1 });
			}
		};
		const float Inward = Arc.bClosed ? 0.f : Turn;
		for (int32 Row = 0; Row <= Last; ++Row)
		{
			AddRow(Angles[Row], Row == 0 ? Inward : Row == Last ? -Inward : 0.f, false);
			if (Row > 0)
			{
				Connect(Row - 1, Row);
			}
		}
		if (!Arc.bClosed)
		{
			AddRow(Angles[0], -Inward, true);
			AddRow(Angles[Last], Inward, true);
			Connect(Last + 1, 0);
			Connect(Last, Last + 2);
		}
	}

	void AddArc(FPrismRingArc Arc, const FPrismShapeDesc& Desc, float Diameter, float PixelScale, FPrismMeshSection& OutMesh)
	{
		const bool bRound = !Arc.bClosed && HasRoundEnds(Desc, Arc.Width);
		const float Turn = Arc.Sweep < 0.f ? -1.f : 1.f;
		float Sweep = FMath::Abs(Arc.Sweep);
		if (bRound)
		{
			// The round ends lie inside the arc, so it ends at the value as a bar does. A shorter arc is a smaller dot.
			Arc.Width = FMath::Min(Arc.Width, Sweep * Arc.Radius);
			Arc.Start += Turn * Arc.Width * 0.5f / Arc.Radius;
			Sweep = FMath::Max(Sweep - Arc.Width / Arc.Radius, DotLength / Arc.Radius);
		}

		float Step = 2.f * FMath::Acos(1.f - MaxCircleError / FMath::Max((Arc.Radius + Arc.Width * 0.5f) * PixelScale, 1.f));
		if (Desc.Fills.ContainsByPredicate([](const FPrismPaint& Paint) { return IsGradient(Paint); }))
		{
			Step = FMath::Min(Step, MaxGradientStep);
		}
		const int32 Sides = FMath::Clamp(FMath::CeilToInt32(Sweep / Step), Arc.bClosed ? MinClosedSides : 1, MaxSides);
		const float Center = Diameter * 0.5f;
		const auto AngleAt = [&](int32 Row) { return Arc.Start + Turn * Sweep * static_cast<float>(Row) / static_cast<float>(Sides); };

		PrismPath::FStrokeMesh Line;
		if (bRound)
		{
			TArray<FVector2f, TInlineAllocator<128>> Points;
			for (int32 Row = 0; Row <= Sides; ++Row)
			{
				Points.Add(PointAt(Center, Arc.Radius, AngleAt(Row)));
			}
			PrismPath::Stroke(Points, false, Arc.Width, 1.f / PixelScale, true, Line);
		}
		else
		{
			TArray<float, TInlineAllocator<128>> Angles;
			for (int32 Row = 0; Row <= Sides; ++Row)
			{
				Angles.Add(AngleAt(Row));
			}
			AddFlatArc(Arc, Angles, Turn, Center, 1.f / PixelScale, Line);
		}
		if (Line.NumVertices() == 0)
		{
			return;
		}

		// Where around the ring each vertex takes an angular gradient's colour: the ends take that of the row beside them.
		const auto SweepPointAt = [&](int32 Vertex)
		{
			int32 Row = Vertex / PerRow;
			if (Row > Sides)
			{
				const FVector2f Position = Line.Positions[Vertex];
				const bool bFirst = FVector2f::DistSquared(Position, PointAt(Center, Arc.Radius, AngleAt(0))) < FVector2f::DistSquared(Position, PointAt(Center, Arc.Radius, AngleAt(Sides)));
				Row = bFirst ? 0 : Sides;
			}
			const float Inward = Row == 0 ? SeamStep : Row == Sides ? -SeamStep : 0.f;
			return PointAt(Center, Arc.Radius, AngleAt(Row) + Turn * Inward);
		};
		const FVector2f Size(Diameter, Diameter);
		for (const FPrismPaint& Paint : Desc.Fills)
		{
			if (Paint.Type == EPrismFillType::Image || !Paint.IsVisible())
			{
				continue;
			}
			const SlateIndex Base = static_cast<SlateIndex>(OutMesh.Vertices.Num());
			for (int32 Vertex = 0; Vertex < Line.NumVertices(); ++Vertex)
			{
				const FVector2f Position = Line.Positions[Vertex];
				FLinearColor Color = Paint.Evaluate(Paint.Type == EPrismFillType::AngularGradient ? SweepPointAt(Vertex) : Position, Size);
				Color.A *= Desc.Opacity * Line.Alphas[Vertex];
				OutMesh.Vertices.Add(FPrismMeshVertex{ Position, FVector2f::ZeroVector, Color });
			}
			for (const uint32 Index : Line.Indices)
			{
				OutMesh.Indices.Add(Base + static_cast<SlateIndex>(Index));
			}
		}
	}
}

void FPrismProgressRing::ComputeArcs(const FPrismProgressLayout& Layout, float Diameter, float From, float To, const FMargin& Padding, FArcs& OutArcs)
{
	OutArcs.Reset();
	const float Outer = Diameter * 0.5f;
	const float Thickness = Layout.Thickness > 0.f ? FMath::Min(Layout.Thickness, Outer) : Outer;
	// Lengths along the ring are measured in the middle of its line.
	const float Middle = Outer - Thickness * 0.5f;
	if (Middle <= 0.f)
	{
		return;
	}
	const float Circumference = UE_TWO_PI * Middle;

	// The bar, from left to right. A segmented one has a gap more than a straight bar: between its two ends, at the top.
	FPrismProgressLayout Bar = Layout;
	Bar.Direction = EPrismProgressDirection::LeftToRight;
	const bool bSegmented = Layout.Segments > 1;
	const float Gap = bSegmented ? FMath::Max(Layout.SegmentGap, 0.f) : 0.f;
	FMargin BarPadding = Padding;
	if (!bSegmented)
	{
		BarPadding.Left = BarPadding.Right = 0.f;
	}
	TArray<FPrismProgressPiece, TInlineAllocator<16>> Pieces;
	PrismBarGeometry::ComputePieces(Bar, FVector2f(Circumference - Gap, Thickness), From, To, BarPadding, Pieces);

	const bool bReversed = Layout.Direction == EPrismProgressDirection::RightToLeft || Layout.Direction == EPrismProgressDirection::BottomToTop;
	const float Turn = bReversed ? -1.f : 1.f;
	for (const FPrismProgressPiece& Piece : Pieces)
	{
		FPrismRingArc Arc;
		Arc.Start = Turn * (Gap * 0.5f + Piece.Position.X) / Middle;
		Arc.Sweep = Turn * Piece.Size.X / Middle;
		Arc.Width = Piece.Size.Y;
		Arc.Radius = Outer - Piece.Position.Y - Piece.Size.Y * 0.5f;
		Arc.bClosed = !bSegmented && Piece.bFull;
		if (Arc.Radius > 0.f)
		{
			OutArcs.Add(Arc);
		}
	}
}

void FPrismProgressRing::Build(const FContent& Content, float Diameter, float PixelScale, FPrismMeshSection& OutMesh)
{
	using namespace PrismProgressRingPrivate;

	OutMesh.Vertices.Reset();
	OutMesh.Indices.Reset();
	const FPrismProgressLayout& Layout = Content.Layout;
	FArcs Arcs;
	const auto AddRange = [&](const FPrismShapeDesc& Desc, float From, float To, const FMargin& Padding, float Rotation = 0.f)
	{
		ComputeArcs(Layout, Diameter, From, To, Padding, Arcs);
		for (FPrismRingArc& Arc : Arcs)
		{
			Arc.Start += Arc.Sweep < 0.f ? -Rotation : Rotation;
			AddArc(Arc, Desc, Diameter, PixelScale, OutMesh);
		}
	};

	AddRange(Content.Track, 0.f, 1.f, FMargin(0.f));
	if (Content.bIndeterminate)
	{
		// A ring has no ends to turn back at: the piece goes round.
		const float Fraction = FMath::Clamp(Layout.MarqueeFraction, 0.05f, 1.f);
		const float From = FMath::Frac(Content.Phase);
		if (Layout.Segments <= 1)
		{
			AddRange(Content.Fill, 0.f, Fraction, Layout.FillPadding, From * UE_TWO_PI);
		}
		else
		{
			// The segments stay where they are and light up in turn.
			AddRange(Content.Fill, From, FMath::Min(From + Fraction, 1.f), Layout.FillPadding);
			AddRange(Content.Fill, 0.f, FMath::Max(From + Fraction - 1.f, 0.f), Layout.FillPadding);
		}
		return;
	}
	if (Content.BufferPercent > Content.Percent)
	{
		AddRange(Content.Buffer, 0.f, Content.BufferPercent, Layout.FillPadding);
	}
	AddRange(Content.Fill, 0.f, Content.Percent, Layout.FillPadding);
}

void FPrismProgressRing::Paint(const FContent& Content, const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FLinearColor& Tint) const
{
	using namespace PrismProgressRingPrivate;

	const FVector2f RoomSize = AllottedGeometry.GetLocalSize();
	const float Diameter = FMath::Min(RoomSize.X, RoomSize.Y);
	const FSlateRenderTransform& Transform = AllottedGeometry.GetAccumulatedRenderTransform();
	float M00, M01, M10, M11;
	Transform.GetMatrix().GetMatrix(M00, M01, M10, M11);
	const float PixelScale = FMath::Sqrt(FMath::Abs(M00 * M11 - M01 * M10));
	if (Diameter <= 0.f || Tint.A <= 0.f || PixelScale <= UE_SMALL_NUMBER)
	{
		return;
	}
	if (bDirty || BuiltScale <= 0.f || FMath::Abs(PixelScale / BuiltScale - 1.f) > ScaleRebuildTolerance || !FMath::IsNearlyEqual(BuiltDiameter, Diameter, 0.01f))
	{
		Build(Content, Diameter, PixelScale, Mesh);
		BuiltDiameter = Diameter;
		BuiltScale = PixelScale;
		bDirty = false;
	}
	if (Mesh.Indices.IsEmpty())
	{
		return;
	}

	// The ring sits in the middle of whatever room it was given.
	const FVector2f Origin = (RoomSize - FVector2f(Diameter, Diameter)) * 0.5f;
	ScratchVertices.SetNumUninitialized(Mesh.Vertices.Num(), EAllowShrinking::No);
	for (int32 Index = 0; Index < Mesh.Vertices.Num(); ++Index)
	{
		const FPrismMeshVertex& Source = Mesh.Vertices[Index];
		FSlateVertex& Target = ScratchVertices[Index];
		Target.TexCoords[0] = 0.f;
		Target.TexCoords[1] = 0.f;
		Target.TexCoords[2] = 1.f;
		Target.TexCoords[3] = 1.f;
		Target.MaterialTexCoords = FVector2f::ZeroVector;
		Target.Position = TransformPoint(Transform, Origin + Source.Position);
		// Slate vertex colours are sRGB encoded; the vertex shader decodes them.
		Target.Color = (Source.Color * Tint).ToFColorSRGB();
		Target.SecondaryColor = FColor(0, 0, 0, 0);
		Target.PixelSize[0] = 0;
		Target.PixelSize[1] = 0;
	}
	// An invalid handle draws with the white texture, which is what untextured geometry wants.
	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, FSlateResourceHandle(), ScratchVertices, Mesh.Indices, nullptr, 0, 0, ESlateDrawEffect::None);
}
