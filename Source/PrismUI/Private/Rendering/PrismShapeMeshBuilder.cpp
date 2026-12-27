#include "Rendering/PrismShapeMesh.h"

#include "Core/PrismStats.h"
#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMeshWriter.h"

using namespace PrismGeom;
using namespace PrismMeshBuild;

void FPrismShapeMesh::Reset()
{
	for (int32 Index = 0; Index < NumSections; ++Index)
	{
		FPrismMeshSection& Section = Sections[Index];
		Section.Brush.Reset();
		Section.bTile = false;
		Section.Vertices.Reset();
		Section.Indices.Reset();
	}
	NumSections = 0;
	NumSectionsBelowBackdrop = 0;
	bLastSectionClosed = false;
}

int32 FPrismShapeMesh::GetNumVertices() const
{
	int32 Total = 0;
	for (const FPrismMeshSection& Section : GetSections())
	{
		Total += Section.Vertices.Num();
	}
	return Total;
}

int32 FPrismShapeMesh::GetNumTriangles() const
{
	int32 Total = 0;
	for (const FPrismMeshSection& Section : GetSections())
	{
		Total += Section.Indices.Num() / 3;
	}
	return Total;
}

FBox2f FPrismShapeMesh::ComputeVisibleBounds() const
{
	FBox2f Bounds(ForceInit);
	for (const FPrismMeshSection& Section : GetSections())
	{
		for (const FPrismMeshVertex& Vertex : Section.Vertices)
		{
			if (Vertex.Color.A >= MinVisibleAlpha)
			{
				Bounds += Vertex.Position;
			}
		}
	}
	return Bounds;
}

FPrismShapeMesh::FMark FPrismShapeMesh::GetEndMark() const
{
	FMark Mark;
	if (NumSections > 0)
	{
		Mark.Section = NumSections - 1;
		Mark.Vertex = Sections[NumSections - 1].Vertices.Num();
	}
	return Mark;
}

void FPrismShapeMesh::TranslateSince(const FMark& Mark, FVector2f Delta)
{
	for (int32 SectionIndex = Mark.Section; SectionIndex < NumSections; ++SectionIndex)
	{
		TArray<FPrismMeshVertex>& Vertices = Sections[SectionIndex].Vertices;
		for (int32 Index = SectionIndex == Mark.Section ? Mark.Vertex : 0; Index < Vertices.Num(); ++Index)
		{
			Vertices[Index].Position += Delta;
		}
	}
}

FPrismMeshSection& FPrismShapeMesh::AcquireSection(const TSharedPtr<const FSlateBrush>& Brush, bool bTile)
{
	if (NumSections > 0 && !bLastSectionClosed)
	{
		FPrismMeshSection& Last = Sections[NumSections - 1];
		if (Last.Brush == Brush && Last.bTile == bTile)
		{
			return Last;
		}
	}
	bLastSectionClosed = false;
	if (NumSections == Sections.Num())
	{
		Sections.AddDefaulted();
	}
	FPrismMeshSection& Section = Sections[NumSections++];
	Section.Brush = Brush;
	Section.bTile = bTile;
	return Section;
}

namespace PrismMeshBuild
{
	void AddSolidRect(FContext& Context, const FRoundedRect& Rect, const FLinearColor& Color)
	{
		if (Rect.IsEmpty() || Color.A < MinVisibleAlpha)
		{
			return;
		}

		// In one colour a cut needs no points between its ends.
		const int32 CornerSegments = Rect.Style.bCut ? 1 : ComputeCornerSegments((Rect.GetMaxRadius() + Context.HalfPixel) * Context.PixelScale);
		FContour Body, Fringe;
		BuildContour(Rect.Offset(-Context.HalfPixel), CornerSegments, nullptr, Body);
		BuildContour(Rect.Offset(Context.HalfPixel), CornerSegments, nullptr, Fringe);

		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		const FLinearColor Clear = WithAlpha(Color, 0.f);
		const SlateIndex BodyBase = Writer.AddContour(Body, [&Color](int32, FVector2f) { return Color; });
		const SlateIndex Center = Writer.AddVertex(Rect.GetCenter(), Color);
		Writer.ConnectFan(Center, BodyBase, Body.Num());
		const SlateIndex FringeBase = Writer.AddContour(Fringe, [&Clear](int32, FVector2f) { return Clear; });
		Writer.ConnectRing(BodyBase, FringeBase, Body.Num(), false);
	}

	void SubdivideForGradient(const FContext& Context, const FRoundedRect& Rect, FEdgeSubdivision& OutSubdivision)
	{
		for (int32 Edge = 0; Edge < 4; ++Edge)
		{
			FVector2f Start, End;
			GetStraightEdge(Rect, Edge, Start, End);
			const int32 NumPieces = FMath::Clamp(FMath::CeilToInt32((End - Start).Size() * Context.PixelScale / 24.f), 1, 16);
			for (int32 Piece = 1; Piece < NumPieces; ++Piece)
			{
				OutSubdivision.AddUnique(Edge, static_cast<float>(Piece) / static_cast<float>(NumPieces));
			}
		}
		OutSubdivision.Sort();
	}
}

namespace
{
	/** A band's vertices are evaluated this far inside the band, so two stops at one position give a hard edge. */
	constexpr float BandEpsilon = 1.e-4f;
	/** Two positions along a gradient closer than this are one. */
	constexpr float CutTolerance = 1.e-5f;
	/** Where the colour jumps, the edge fringe turns from one colour into the other over this many pixels. */
	constexpr float HardCutPixels = 0.05f;
	/**
	 * Radial and angular wedges: at most this long along the farthest edge, in pixels, within these counts. At 48 wedges
	 * a radial chord is within 0.25 % of the arc it stands for, and an angular wedge holds 1/48 of the sweep.
	 */
	constexpr float WedgeArcPixels = 24.f;
	constexpr int32 MinWedges = 48;
	constexpr int32 MaxWedges = 64;
	/** An angular gradient has every colour at its centre: only this many pixels around it keep one colour per wedge. */
	constexpr float AngularCenterPixels = 1.f;
	/**
	 * Each ring of an angular wedge reaches this many times farther from the centre than the one inside it. The GPU
	 * blends colours evenly along a triangle edge while the sweep turns fastest near the centre, so an edge between
	 * radii far apart puts the colours in the wrong place.
	 */
	constexpr float AngularRingRatio = 2.f;
	/** Straight edges of radial and angular fills get a point this often, in pixels, so the edge fringe follows the colours. */
	constexpr float CurvedFillEdgePixels = 12.f;
	constexpr int32 MaxCurvedFillEdgePieces = 32;

	/**
	 * Positions along a gradient where the mesh has to be cut: every stop, plus extra cuts between two stops when they
	 * blend in sRGB space. Vertex colours are interpolated linearly by the GPU, so a blend that is not linear has to be
	 * approximated by short linear pieces.
	 */
	void CollectStopCuts(const FPrismPaint& Paint, TArray<float, TInlineAllocator<48>>& OutCuts)
	{
		for (int32 Index = 0; Index + 1 < Paint.Stops.Num(); ++Index)
		{
			const FPrismPaintStop& From = Paint.Stops[Index];
			const FPrismPaintStop& To = Paint.Stops[Index + 1];
			int32 NumPieces = 1;
			if (Paint.bInterpolateInSRGB)
			{
				const float MaxDelta = FMath::Max3(FMath::Abs(From.Color.R - To.Color.R), FMath::Abs(From.Color.G - To.Color.G), FMath::Abs(From.Color.B - To.Color.B));
				NumPieces = FMath::Clamp(FMath::CeilToInt32(MaxDelta * 8.f), 1, 8);
			}
			for (int32 Piece = 0; Piece <= NumPieces; ++Piece)
			{
				OutCuts.Add(FMath::Lerp(From.Position, To.Position, static_cast<float>(Piece) / static_cast<float>(NumPieces)));
			}
		}
		OutCuts.Sort();
		for (int32 Index = OutCuts.Num() - 1; Index > 0; --Index)
		{
			if (FMath::IsNearlyEqual(OutCuts[Index], OutCuts[Index - 1], CutTolerance))
			{
				OutCuts.RemoveAt(Index);
			}
		}
	}

	/** Whether the colour jumps at a cut: two stops at one position. */
	bool IsHardCut(const FPrismPaint& Paint, float Cut)
	{
		for (int32 Index = 0; Index + 1 < Paint.Stops.Num(); ++Index)
		{
			if (FMath::IsNearlyEqual(Paint.Stops[Index].Position, Cut, CutTolerance) && FMath::IsNearlyEqual(Paint.Stops[Index + 1].Position, Cut, CutTolerance))
			{
				return true;
			}
		}
		return false;
	}

	/**
	 * Cuts a polygon into bands across a direction along which the gradient position grows linearly,
	 * T = (Dot(Direction, Point) - Origin) / Length, one band between two cuts. Each vertex is coloured by the stops at
	 * PointT, its exact position in the gradient, kept inside its band.
	 */
	void AddBands(FContext& Context, const FPrismPaint& Paint, FWriter& Writer, const FPolygon& Polygon, FVector2f Direction, float Origin, float Length,
		TConstArrayView<float> Cuts, TFunctionRef<float(FVector2f)> PointT)
	{
		const float Opacity = Context.Opacity;
		const auto EmitBand = [&](const FPolygon& Band, float FromT, float ToT)
		{
			const float MinT = FromT + BandEpsilon;
			const float MaxT = FMath::Max(ToT - BandEpsilon, MinT);
			Writer.AddConvexPolygon(Band, [&](FVector2f Point, FLinearColor& OutColor, FVector2f&)
			{
				OutColor = Paint.EvaluateStops(FMath::Clamp(PointT(Point), MinT, MaxT));
				OutColor.A *= Opacity;
			});
		};

		if (Length <= UE_SMALL_NUMBER)
		{
			EmitBand(Polygon, -UE_BIG_NUMBER, UE_BIG_NUMBER);
			return;
		}

		FPolygon Remaining = Polygon;
		FPolygon Lower, Upper;
		float PreviousCut = -UE_BIG_NUMBER;
		for (const float Cut : Cuts)
		{
			const float Distance = Cut * Length + Origin;
			ClipPolygon(Remaining, -Direction, -Distance, Lower);
			ClipPolygon(Remaining, Direction, Distance, Upper);
			EmitBand(Lower, PreviousCut, Cut);
			Remaining = Upper;
			PreviousCut = Cut;
			if (Remaining.Num() < 3)
			{
				return;
			}
		}
		EmitBand(Remaining, PreviousCut, UE_BIG_NUMBER);
	}

	void AddLinearInterior(FContext& Context, const FPrismPaint& Paint, FWriter& Writer, const FPolygon& Polygon, TConstArrayView<float> Cuts)
	{
		// The CSS gradient line of FPrismPaint::LinearT: through the centre, 0 and 1 on the corners it points from and to.
		const float Radians = FMath::DegreesToRadians(Paint.AngleDegrees);
		const FVector2f Direction(FMath::Sin(Radians), -FMath::Cos(Radians));
		const float Length = FMath::Abs(Context.Size.X * Direction.X) + FMath::Abs(Context.Size.Y * Direction.Y);
		const float CenterDot = FVector2f::DotProduct(Context.Size * 0.5f, Direction);
		AddBands(Context, Paint, Writer, Polygon, Direction, CenterDot - 0.5f * Length, Length, Cuts,
			[&Paint, &Context](FVector2f Point) { return Paint.LinearT(Point, Context.Size); });
	}

	float FarthestCornerDistance(const FContext& Context, FVector2f Center)
	{
		float MaxDistance = 0.f;
		for (const FVector2f Corner : { FVector2f(0.f, 0.f), FVector2f(Context.Size.X, 0.f), FVector2f(0.f, Context.Size.Y), Context.Size })
		{
			MaxDistance = FMath::Max(MaxDistance, (Corner - Center).Size());
		}
		return MaxDistance;
	}

	/** Enough wedges around Center that each is at most WedgeArcPixels long at the farthest corner of the shape. */
	int32 ComputeNumWedges(const FContext& Context, FVector2f Center)
	{
		const float Pixels = FarthestCornerDistance(Context, Center) * Context.PixelScale;
		return FMath::Clamp(FMath::CeilToInt32(UE_TWO_PI * Pixels / WedgeArcPixels), MinWedges, MaxWedges);
	}

	/** The direction of a sweep angle: 0 is up, angles grow clockwise in a y-down space. */
	FVector2f SweepDirection(float Angle)
	{
		return FVector2f(FMath::Sin(Angle), -FMath::Cos(Angle));
	}

	/** Clips a polygon to the wedge that turns clockwise from one ray to the next, less than half a turn apart. */
	void ClipBetweenRays(const FPolygon& Polygon, FVector2f Center, FVector2f FromDirection, FVector2f ToDirection, FPolygon& Scratch, FPolygon& OutWedge)
	{
		// The normal that points clockwise from a direction, in a y-down space.
		const FVector2f FromNormal(-FromDirection.Y, FromDirection.X);
		const FVector2f ToNormal(-ToDirection.Y, ToDirection.X);
		ClipPolygon(Polygon, FromNormal, FVector2f::DotProduct(Center, FromNormal), Scratch);
		ClipPolygon(Scratch, -ToNormal, -FVector2f::DotProduct(Center, ToNormal), OutWedge);
	}

	/**
	 * Radial gradients are cut into narrow wedges around the centre. Inside one wedge, the ellipse where the gradient
	 * reaches a given T is close to a straight chord, the chords of all T are parallel, and T grows linearly across
	 * them: each wedge is a small linear gradient, cut into bands like one. The wedges are even on the ellipse, not in
	 * screen angle, so every chord is equally close to its arc however stretched the ellipse is.
	 */
	void AddRadialInterior(FContext& Context, const FPrismPaint& Paint, FWriter& Writer, const FPolygon& Polygon, TConstArrayView<float> Cuts)
	{
		const FVector2f Center = Paint.Center * Context.Size;
		const FVector2f RadiusUnits(FMath::Max(Paint.Radius.X * Context.Size.X, UE_KINDA_SMALL_NUMBER), FMath::Max(Paint.Radius.Y * Context.Size.Y, UE_KINDA_SMALL_NUMBER));
		const int32 NumWedges = ComputeNumWedges(Context, Center);
		// Where a sweep angle of the unit circle reaches T = 1 on the ellipse, from the centre.
		const auto UnitPoint = [&RadiusUnits](int32 Index, int32 Count)
		{
			return SweepDirection(UE_TWO_PI * static_cast<float>(Index) / static_cast<float>(Count)) * RadiusUnits;
		};

		FPolygon Scratch, Wedge;
		for (int32 Index = 0; Index < NumWedges; ++Index)
		{
			const FVector2f FromUnit = UnitPoint(Index, NumWedges);
			const FVector2f ToUnit = UnitPoint(Index + 1, NumWedges);
			ClipBetweenRays(Polygon, Center, FromUnit.GetSafeNormal(), ToUnit.GetSafeNormal(), Scratch, Wedge);
			if (Wedge.Num() < 3)
			{
				continue;
			}
			const FVector2f Chord = ToUnit - FromUnit;
			FVector2f Normal = FVector2f(Chord.Y, -Chord.X).GetSafeNormal();
			if (FVector2f::DotProduct(Normal, FromUnit) < 0.f)
			{
				Normal = -Normal;
			}
			AddBands(Context, Paint, Writer, Wedge, Normal, FVector2f::DotProduct(Normal, Center), FVector2f::DotProduct(Normal, FromUnit), Cuts,
				[&Paint, &Context](FVector2f Point) { return Paint.RadialT(Point, Context.Size); });
		}
	}

	/**
	 * Angular gradients are cut into wedges around the centre, at every stop cut and narrow enough that the colour across
	 * a wedge follows the sweep, and each wedge into rings (AngularRingRatio). A wedge's vertices are coloured by their
	 * own place in the sweep, kept inside the wedge. The centre has every colour: a sliver of AngularCenterPixels around
	 * it keeps the colour of each wedge's middle.
	 */
	void AddAngularInterior(FContext& Context, const FPrismPaint& Paint, FWriter& Writer, const FPolygon& Polygon, TConstArrayView<float> Cuts)
	{
		const FVector2f Center = Paint.Center * Context.Size;
		const float StartRadians = FMath::DegreesToRadians(Paint.AngleDegrees);
		const float InnerRadius = AngularCenterPixels / FMath::Max(Context.PixelScale, UE_KINDA_SMALL_NUMBER);
		const float OuterRadius = FarthestCornerDistance(Context, Center);
		const float Opacity = Context.Opacity;

		const int32 NumWedges = ComputeNumWedges(Context, Center);
		TArray<float, TInlineAllocator<192>> Edges;
		for (int32 Index = 0; Index <= NumWedges; ++Index)
		{
			Edges.Add(static_cast<float>(Index) / static_cast<float>(NumWedges));
		}
		for (const float Cut : Cuts)
		{
			if (Cut > 0.f && Cut < 1.f)
			{
				Edges.Add(Cut);
			}
		}
		Edges.Sort();

		FPolygon Scratch, Wedge, Inside, Outside;
		for (int32 Index = 0; Index + 1 < Edges.Num(); ++Index)
		{
			const float FromT = Edges[Index];
			const float ToT = Edges[Index + 1];
			if (ToT - FromT < 1.e-5f)
			{
				continue;
			}
			const float FromAngle = StartRadians + FromT * UE_TWO_PI;
			const float ToAngle = StartRadians + ToT * UE_TWO_PI;
			ClipBetweenRays(Polygon, Center, SweepDirection(FromAngle), SweepDirection(ToAngle), Scratch, Wedge);
			if (Wedge.Num() < 3)
			{
				continue;
			}

			const float MinT = FromT + BandEpsilon;
			const float MaxT = FMath::Max(ToT - BandEpsilon, MinT);
			const auto VertexFn = [&](FVector2f Point, FLinearColor& OutColor, FVector2f&)
			{
				float T = (FromT + ToT) * 0.5f;
				if (!(Point - Center).IsNearlyZero(0.01f))
				{
					T = Paint.AngularT(Point, Context.Size);
					// Bring the position onto this wedge's side of the seam before clamping.
					if (T < FromT - 0.5f)
					{
						T += 1.f;
					}
					else if (T > ToT + 0.5f)
					{
						T -= 1.f;
					}
				}
				OutColor = Paint.EvaluateStops(FMath::Clamp(T, MinT, MaxT));
				OutColor.A *= Opacity;
			};

			// Rings: a chord across the wedge where its rays reach each radius, from the sliver at the centre outward.
			const FVector2f Middle = SweepDirection((FromAngle + ToAngle) * 0.5f);
			const float MiddleDot = FVector2f::DotProduct(Middle, Center);
			const float HalfAngleCos = FMath::Cos((ToAngle - FromAngle) * 0.5f);
			for (float Radius = InnerRadius; Wedge.Num() >= 3; Radius *= AngularRingRatio)
			{
				if (Radius >= OuterRadius)
				{
					Writer.AddConvexPolygon(Wedge, VertexFn);
					break;
				}
				const float Split = MiddleDot + Radius * HalfAngleCos;
				ClipPolygon(Wedge, -Middle, -Split, Inside);
				Writer.AddConvexPolygon(Inside, VertexFn);
				ClipPolygon(Wedge, Middle, Split, Outside);
				Wedge = Outside;
			}
		}
	}

	void AddGradientFill(FContext& Context, const FPrismPaint& Paint)
	{
		const FRoundedRect BodyRect = Context.Shape.Offset(-Context.HalfPixel);
		const FRoundedRect FringeRect = Context.Shape.Offset(Context.HalfPixel);
		const int32 CornerSegments = ComputeCornerSegments((Context.Shape.GetMaxRadius() + Context.HalfPixel) * Context.PixelScale);

		// The straight edges get extra points where the colour changes direction, so the one-pixel fringe follows the
		// same colours as the interior.
		TArray<float, TInlineAllocator<48>> Cuts;
		FEdgeSubdivision Subdivision;
		CollectStopCuts(Paint, Cuts);
		for (int32 Edge = 0; Edge < 4; ++Edge)
		{
			FVector2f Start, End;
			GetStraightEdge(BodyRect, Edge, Start, End);
			if (Paint.Type == EPrismFillType::LinearGradient)
			{
				const float StartT = Paint.LinearT(Start, Context.Size);
				const float EndT = Paint.LinearT(End, Context.Size);
				if (!FMath::IsNearlyEqual(StartT, EndT, 1.e-5f))
				{
					const float EdgePixels = (End - Start).Size() * Context.PixelScale;
					for (const float Cut : Cuts)
					{
						const float Param = (Cut - StartT) / (EndT - StartT);
						if (IsHardCut(Paint, Cut))
						{
							Subdivision.AddHardCut(Edge, Param, HardCutPixels / EdgePixels);
						}
						else
						{
							Subdivision.AddUnique(Edge, Param);
						}
					}
				}
			}
			else
			{
				const int32 NumPieces = FMath::Clamp(FMath::CeilToInt32((End - Start).Size() * Context.PixelScale / CurvedFillEdgePixels), 1, MaxCurvedFillEdgePieces);
				for (int32 Piece = 1; Piece < NumPieces; ++Piece)
				{
					Subdivision.AddUnique(Edge, static_cast<float>(Piece) / static_cast<float>(NumPieces));
				}
			}
		}
		Subdivision.Sort();

		FContour Body, Fringe;
		BuildContour(BodyRect, CornerSegments, &Subdivision, Body);
		BuildContour(FringeRect, CornerSegments, &Subdivision, Fringe);

		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));

		FPolygon Polygon;
		Polygon.Append(Body.Points);
		switch (Paint.Type)
		{
		case EPrismFillType::LinearGradient:
			AddLinearInterior(Context, Paint, Writer, Polygon, Cuts);
			break;
		case EPrismFillType::AngularGradient:
			AddAngularInterior(Context, Paint, Writer, Polygon, Cuts);
			break;
		default:
			AddRadialInterior(Context, Paint, Writer, Polygon, Cuts);
			break;
		}

		const float Opacity = Context.Opacity;
		const SlateIndex BodyBase = Writer.AddContour(Body, [&](int32, FVector2f Point)
		{
			FLinearColor Color = Paint.Evaluate(Point, Context.Size);
			Color.A *= Opacity;
			return Color;
		});
		const SlateIndex FringeBase = Writer.AddContour(Fringe, [&](int32 Index, FVector2f)
		{
			return WithAlpha(Writer.Section.Vertices[BodyBase + Index].Color, 0.f);
		});
		Writer.ConnectRing(BodyBase, FringeBase, Body.Num(), false);
	}

	void AddImageFill(FContext& Context, const FPrismPaint& Paint)
	{
		if (!Paint.Brush.IsValid())
		{
			return;
		}

		FLinearColor Tint = Paint.Color;
		Tint.A *= Context.Opacity;

		const FVector2f ImageSize(Paint.Brush->ImageSize.X, Paint.Brush->ImageSize.Y);
		EPrismImageFit Fit = Paint.ImageFit;
		if (ImageSize.X <= 0.f || ImageSize.Y <= 0.f)
		{
			// Without a known image size there is no aspect ratio to keep.
			Fit = EPrismImageFit::Stretch;
		}
		if (Fit == EPrismImageFit::NineSlice)
		{
			AddNineSliceFill(Context, Paint, ImageSize, Tint);
			return;
		}

		// Where the image lies in the shape's local space.
		FVector2f ImageOrigin = FVector2f::ZeroVector;
		FVector2f ImageExtent = Context.Size;
		if (Fit == EPrismImageFit::Fill || Fit == EPrismImageFit::Fit)
		{
			const float ScaleX = Context.Size.X / ImageSize.X;
			const float ScaleY = Context.Size.Y / ImageSize.Y;
			const float Scale = Fit == EPrismImageFit::Fill ? FMath::Max(ScaleX, ScaleY) : FMath::Min(ScaleX, ScaleY);
			ImageExtent = ImageSize * Scale;
			ImageOrigin = (Context.Size - ImageExtent) * 0.5f;
		}
		else if (Fit == EPrismImageFit::Tile)
		{
			ImageExtent = ImageSize;
		}
		const auto UVAt = [&](FVector2f Point) { return (Point - ImageOrigin) / ImageExtent; };

		const FRoundedRect BodyRect = Context.Shape.Offset(-Context.HalfPixel);
		const int32 CornerSegments = ComputeCornerSegments((Context.Shape.GetMaxRadius() + Context.HalfPixel) * Context.PixelScale);
		FContour Body;
		BuildContour(BodyRect, CornerSegments, nullptr, Body);

		FWriter Writer(Context.Mesh.AcquireSection(Paint.Brush, Fit == EPrismImageFit::Tile));

		if (Fit == EPrismImageFit::Fit)
		{
			// The image does not reach every edge: cut the shape to the image so nothing samples outside it.
			FPolygon Polygon, Scratch;
			Polygon.Append(Body.Points);
			ClipPolygon(Polygon, FVector2f(1.f, 0.f), ImageOrigin.X, Scratch);
			ClipPolygon(Scratch, FVector2f(-1.f, 0.f), -(ImageOrigin.X + ImageExtent.X), Polygon);
			ClipPolygon(Polygon, FVector2f(0.f, 1.f), ImageOrigin.Y, Scratch);
			ClipPolygon(Scratch, FVector2f(0.f, -1.f), -(ImageOrigin.Y + ImageExtent.Y), Polygon);
			Writer.AddConvexPolygon(Polygon, [&](FVector2f Point, FLinearColor& OutColor, FVector2f& OutUV)
			{
				OutColor = Tint;
				OutUV = UVAt(Point);
			});
			return;
		}

		FContour Fringe;
		BuildContour(Context.Shape.Offset(Context.HalfPixel), CornerSegments, nullptr, Fringe);

		const SlateIndex BodyBase = static_cast<SlateIndex>(Writer.Section.Vertices.Num());
		for (const FVector2f& Point : Body.Points)
		{
			Writer.AddVertex(Point, Tint, UVAt(Point));
		}
		const SlateIndex Center = Writer.AddVertex(BodyRect.GetCenter(), Tint, UVAt(BodyRect.GetCenter()));
		Writer.ConnectFan(Center, BodyBase, Body.Num());

		const SlateIndex FringeBase = static_cast<SlateIndex>(Writer.Section.Vertices.Num());
		const FLinearColor Clear = WithAlpha(Tint, 0.f);
		for (const FVector2f& Point : Fringe.Points)
		{
			Writer.AddVertex(Point, Clear, UVAt(Point));
		}
		Writer.ConnectRing(BodyBase, FringeBase, Body.Num(), false);
	}

	void AddFillLayer(FContext& Context, const FPrismPaint& Paint)
	{
		switch (Paint.Type)
		{
		case EPrismFillType::Solid:
		{
			FLinearColor Color = Paint.Color;
			Color.A *= Context.Opacity;
			AddSolidRect(Context, Context.Shape, Color);
			break;
		}
		case EPrismFillType::Image:
			AddImageFill(Context, Paint);
			break;
		default:
			AddGradientFill(Context, Paint);
			break;
		}
	}

	void AddFill(FContext& Context, const FPrismPaint& Paint)
	{
		if (!Paint.IsVisible())
		{
			return;
		}
		if (!Paint.HasOwnGeometry())
		{
			AddFillLayer(Context, Paint);
			return;
		}

		// A layer of its own size is built as a shape of that size at the origin, so its gradient and image map to
		// it, then moved into place.
		const FMargin& Padding = Paint.Padding;
		const FRoundedRect Area = Context.Shape.Inset(Padding.Left, Padding.Top, Padding.Right, Padding.Bottom);
		if (Area.IsEmpty())
		{
			return;
		}
		FContext Local = Context;
		Local.Size = Area.GetSize();
		Local.Shape = Paint.bHasCornerRadii ? FRoundedRect::Make(Local.Size, Paint.CornerRadii, Context.Shape.Style) : Area.Translated(-Area.Min);
		const FPrismShapeMesh::FMark Mark = Context.Mesh.GetEndMark();
		AddFillLayer(Local, Paint);
		Context.Mesh.TranslateSince(Mark, Area.Min);
	}

}

namespace PrismMeshBuild
{
	void AddStroke(FContext& Context, const FPrismStrokeLayer& Stroke)
	{
		if (!Stroke.IsVisible())
		{
			return;
		}
		if (Stroke.IsDashed())
		{
			AddDashedStroke(Context, Stroke);
			return;
		}

		const float Widths[4] =
		{
			FMath::Max(Stroke.Widths.Left, 0.f), FMath::Max(Stroke.Widths.Top, 0.f),
			FMath::Max(Stroke.Widths.Right, 0.f), FMath::Max(Stroke.Widths.Bottom, 0.f)
		};

		// How far the stroke reaches outside and inside the shape edge, as a share of its width.
		float OuterShare = 0.f;
		switch (Stroke.Alignment)
		{
		case EPrismStrokeAlignment::Center: OuterShare = 0.5f; break;
		case EPrismStrokeAlignment::Outside: OuterShare = 1.f; break;
		default: break;
		}
		if (FMath::Min(FMath::Min3(Widths[0], Widths[1], Widths[2]), Widths[3]) <= 0.f)
		{
			AddOpenStroke(Context, Stroke, FMargin(Widths[0], Widths[1], Widths[2], Widths[3]), OuterShare);
			return;
		}
		const float InnerShare = 1.f - OuterShare;

		const FRoundedRect OuterRect = Context.Shape.Inset(-Widths[0] * OuterShare, -Widths[1] * OuterShare, -Widths[2] * OuterShare, -Widths[3] * OuterShare);
		const FRoundedRect InnerRect = Context.Shape.Inset(Widths[0] * InnerShare, Widths[1] * InnerShare, Widths[2] * InnerShare, Widths[3] * InnerShare);

		// A side thinner than a pixel cannot hold a full fringe on both edges. Its fringe shrinks to half the width and
		// its alpha drops by the same share, so a 0.5 px line reads as a 1 px line at half strength instead of vanishing
		// or turning inside out.
		float Fringe[4];
		float Coverage[4];
		for (int32 Side = 0; Side < 4; ++Side)
		{
			Fringe[Side] = FMath::Min(Context.HalfPixel, Widths[Side] * 0.5f);
			Coverage[Side] = FMath::Min(1.f, Widths[Side] / (2.f * Context.HalfPixel));
		}

		const FRoundedRect Rects[4] =
		{
			OuterRect.Inset(-Fringe[0], -Fringe[1], -Fringe[2], -Fringe[3]),
			OuterRect.Inset(Fringe[0], Fringe[1], Fringe[2], Fringe[3]),
			InnerRect.Inset(-Fringe[0], -Fringe[1], -Fringe[2], -Fringe[3]),
			InnerRect.Inset(Fringe[0], Fringe[1], Fringe[2], Fringe[3])
		};

		const int32 CornerSegments = ComputeCornerSegments(Rects[0].GetMaxRadius() * Context.PixelScale);

		const bool bGradient = !Stroke.bPerSideColors && Stroke.Paint.Type != EPrismFillType::Solid && Stroke.Paint.Type != EPrismFillType::Image;
		FEdgeSubdivision Subdivision;
		if (bGradient)
		{
			SubdivideForGradient(Context, OuterRect, Subdivision);
		}

		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		const float Opacity = Context.Opacity;
		FContour Contour;
		SlateIndex Bases[4];
		for (int32 Index = 0; Index < 4; ++Index)
		{
			BuildContour(Rects[Index], CornerSegments, bGradient ? &Subdivision : nullptr, Contour);
			const bool bEdgeOfStroke = Index == 0 || Index == 3;
			Bases[Index] = Writer.AddContour(Contour, [&](int32 PointIndex, FVector2f Point)
			{
				const uint8 Side = Contour.Sides[PointIndex];
				FLinearColor Color = Stroke.bPerSideColors ? Stroke.SideColors[Side] : Stroke.Paint.Evaluate(Point, Context.Size);
				Color.A = bEdgeOfStroke ? 0.f : Color.A * Opacity * Coverage[Side];
				return Color;
			});
		}
		const int32 NumPoints = Contour.Num();
		Writer.ConnectRing(Bases[0], Bases[1], NumPoints, true);
		Writer.ConnectRing(Bases[1], Bases[2], NumPoints, true);
		Writer.ConnectRing(Bases[2], Bases[3], NumPoints, true);
	}
}

void FPrismShapeMeshBuilder::Build(const FPrismShapeDesc& Desc, const FPrismShapeBuildParams& Params, FPrismShapeMesh& OutMesh)
{
	PRISM_SCOPE_CYCLE(STAT_PrismMeshBuild, "PrismUI.ShapeMeshBuild");
	INC_DWORD_STAT(STAT_PrismMeshBuilds);
#if !UE_BUILD_SHIPPING
	++PrismStats::MeshesBuilt;
#endif
	OutMesh.Reset();
	if (Params.Size.X <= 0.f || Params.Size.Y <= 0.f || !Desc.HasAnythingToDraw())
	{
		return;
	}

	const float PixelScale = FMath::Max(Params.PixelScale, 0.01f);
	FContext Context
	{
		Desc,
		OutMesh,
		Params.Size,
		PixelScale,
		0.5f / PixelScale,
		FRoundedRect::Make(Params.Size, Desc.CornerRadii, FCornerStyle{ Desc.bCutCorners, Desc.CornerSmoothing }),
		FMath::Clamp(Desc.Opacity, 0.f, 1.f),
		Desc.HasOpaqueFill()
	};

	// The first shadow in the list is the top one, so draw from the end of the list.
	for (int32 Index = Desc.Shadows.Num() - 1; Index >= 0; --Index)
	{
		if (!Desc.Shadows[Index].bInner && Desc.Shadows[Index].IsVisible())
		{
			AddDropShadow(Context, Desc.Shadows[Index]);
		}
	}

	OutMesh.NumSectionsBelowBackdrop = OutMesh.GetSections().Num();
	if (Desc.BackgroundBlur > 0.f)
	{
		// What follows has to be drawn after the blur, so it cannot share a section with the drop shadows.
		OutMesh.CloseSection();
	}

	for (const FPrismPaint& Fill : Desc.Fills)
	{
		AddFill(Context, Fill);
	}

	for (int32 Index = Desc.Shadows.Num() - 1; Index >= 0; --Index)
	{
		if (Desc.Shadows[Index].bInner && Desc.Shadows[Index].IsVisible())
		{
			AddInnerShadow(Context, Desc.Shadows[Index]);
		}
	}

	for (const FPrismStrokeLayer& Stroke : Desc.Strokes)
	{
		AddStroke(Context, Stroke);
	}
}
