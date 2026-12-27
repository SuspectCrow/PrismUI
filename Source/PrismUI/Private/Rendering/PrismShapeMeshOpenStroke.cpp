#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMeshWriter.h"

using namespace PrismGeom;

/**
 * Strokes that do not go all the way round: at least one side has a width and at least one has none.
 *
 * Each run of sides with a width is a strip between the outer and the inner outline. Where a run ends, the corner belongs
 * to the side with the width. Under a rounded or cut corner the stroke gets thinner until nothing is left, as in CSS.
 * Where the stroke is thicker than the corner is large it ends on the shape's own edge, with the soft edge every other
 * edge has.
 */
namespace PrismMeshBuild
{
	namespace
	{
		/** The side the outline comes from and the one it goes to at each corner, clockwise from the top-left one. */
		constexpr int32 SideBefore[4] = { Side_Left, Side_Top, Side_Right, Side_Bottom };
		constexpr int32 SideAfter[4] = { Side_Top, Side_Right, Side_Bottom, Side_Left };
		/** Out of the shape, for each side. */
		const FVector2f SideNormals[4] = { FVector2f(-1.f, 0.f), FVector2f(0.f, -1.f), FVector2f(1.f, 0.f), FVector2f(0.f, 1.f) };

		/** Across the stroke: clear, full, full, clear. */
		struct FRow
		{
			FVector2f Points[4];
			float Coverage = 0.f;
			int32 Side = 0;
		};
		typedef TArray<FRow, TInlineAllocator<96>> FRows;

		/** How far a corner between two edges moves when both move out by one. */
		FVector2f Miter(FVector2f NormalA, FVector2f NormalB)
		{
			return (NormalA + NormalB) / FMath::Max(1.f + FVector2f::DotProduct(NormalA, NormalB), 0.25f);
		}

		/** Out of a clockwise outline, for the edge between two of its points. */
		FVector2f EdgeNormal(FVector2f From, FVector2f To)
		{
			const FVector2f Direction = (To - From).GetSafeNormal();
			return FVector2f(Direction.Y, -Direction.X);
		}

		/** The first point after Index that is somewhere else, walking by Step. */
		FVector2f Neighbour(const FContour& Contour, int32 Index, int32 Step)
		{
			const int32 Num = Contour.Num();
			for (int32 Count = 1; Count < Num; ++Count)
			{
				const FVector2f Point = Contour.Points[(Index + (Step * Count) % Num + Num) % Num];
				if (FVector2f::Distance(Point, Contour.Points[Index]) > SamePoint)
				{
					return Point;
				}
			}
			return Contour.Points[Index];
		}

		FVector2f MiterAt(const FContour& Contour, int32 Index)
		{
			const FVector2f Point = Contour.Points[Index];
			return Miter(EdgeNormal(Neighbour(Contour, Index, -1), Point), EdgeNormal(Point, Neighbour(Contour, Index, 1)));
		}

		/** The outlines without their soft edges, and what the ends need to know of the stroke. */
		struct FEnds
		{
			const FContour& Outer;
			const FContour& Inner;
			const FRoundedRect& InnerRect;
			int32 CornerSegments;
			float HalfPixel;
		};

		/** An end where both outlines meet on the side without a width. Rows from the side with the width outward. */
		void AddTaperedEnd(const FEnds& Ends, int32 Corner, int32 Side, int32 Step, FRows& Out)
		{
			struct FPair
			{
				FVector2f Outer, Inner, OuterMiter, InnerMiter;
				float Thickness = 0.f;
			};
			const auto Add = [&](const FPair& Pair)
			{
				// Thinner than a pixel it fades, as a thin side does.
				const float Fringe = FMath::Min(Ends.HalfPixel, Pair.Thickness * 0.5f);
				Out.Add({ { Pair.Outer + Pair.OuterMiter * Fringe, Pair.Outer - Pair.OuterMiter * Fringe,
					Pair.Inner + Pair.InnerMiter * Fringe, Pair.Inner - Pair.InnerMiter * Fringe },
					FMath::Min(1.f, Pair.Thickness / (2.f * Ends.HalfPixel)), Side });
			};
			const float Pixel = 2.f * Ends.HalfPixel;
			const int32 Base = Corner * (Ends.CornerSegments + 1);
			FPair Previous;
			for (int32 Count = 0; Count <= Ends.CornerSegments; ++Count)
			{
				const int32 Index = Base + (Step > 0 ? Count : Ends.CornerSegments - Count);
				FPair Pair;
				Pair.Outer = Ends.Outer.Points[Index];
				Pair.Inner = Ends.Inner.Points[Index];
				Pair.OuterMiter = MiterAt(Ends.Outer, Index);
				Pair.InnerMiter = MiterAt(Ends.Inner, Index);
				Pair.Thickness = FMath::Max(FVector2f::DotProduct(Pair.Outer - Pair.Inner, Pair.OuterMiter) / FMath::Max(Pair.OuterMiter.SizeSquared(), UE_SMALL_NUMBER), 0.f);
				if (Count > 0 && Previous.Thickness > Pixel && Pair.Thickness < Pixel)
				{
					// Full strength up to where it is one pixel thick: a cut has no points of its own on the way.
					const float Alpha = (Previous.Thickness - Pixel) / (Previous.Thickness - Pair.Thickness);
					FPair Thin;
					Thin.Outer = FMath::Lerp(Previous.Outer, Pair.Outer, Alpha);
					Thin.Inner = FMath::Lerp(Previous.Inner, Pair.Inner, Alpha);
					Thin.OuterMiter = FMath::Lerp(Previous.OuterMiter, Pair.OuterMiter, Alpha);
					Thin.InnerMiter = FMath::Lerp(Previous.InnerMiter, Pair.InnerMiter, Alpha);
					Thin.Thickness = Pixel;
					Add(Thin);
				}
				Add(Pair);
				Previous = Pair;
			}
		}

		/** An end on the shape's own edge: the outer outline is followed until it meets the line of the inner one. */
		void AddCappedEnd(const FEnds& Ends, int32 Corner, int32 Side, int32 Step, float Width, FRows& Out)
		{
			const FVector2f Normal = SideNormals[Side];
			const FVector2f OnLine = Normal.X + Normal.Y < 0.f ? Ends.InnerRect.Min : Ends.InnerRect.Max;
			const auto Height = [&](FVector2f Point) { return FVector2f::DotProduct(Point - OnLine, Normal); };

			const int32 Num = Ends.Outer.Num();
			const int32 First = Corner * (Ends.CornerSegments + 1) + (Step > 0 ? 0 : Ends.CornerSegments);
			TArray<FVector2f, TInlineAllocator<80>> Edge;
			Edge.Add(Ends.Outer.Points[First]);
			FVector2f Meeting = Edge[0];
			// This corner and the next one: a stroke as thick as the shape goes on around that one.
			for (int32 Count = 1; Count < 2 * (Ends.CornerSegments + 1); ++Count)
			{
				const FVector2f Point = Ends.Outer.Points[(First + Step * Count + 2 * Num) % Num];
				const float Before = Height(Edge.Last());
				const float After = Height(Point);
				Meeting = Point;
				if (After <= SamePoint)
				{
					Meeting = Before - After > UE_SMALL_NUMBER ? FMath::Lerp(Edge.Last(), Point, FMath::Clamp(Before / (Before - After), 0.f, 1.f)) : Point;
					break;
				}
				if (FVector2f::Distance(Point, Edge.Last()) > SamePoint)
				{
					Edge.Add(Point);
				}
			}
			while (Edge.Num() > 1 && FVector2f::Distance(Edge.Last(), Meeting) <= SamePoint)
			{
				Edge.Pop(EAllowShrinking::No);
			}

			const auto NormalOf = [Step](FVector2f From, FVector2f To) { return Step > 0 ? EdgeNormal(From, To) : EdgeNormal(To, From); };
			const float Fringe = FMath::Min(Ends.HalfPixel, Width * 0.5f);
			const float Coverage = FMath::Min(1.f, Width / (2.f * Ends.HalfPixel));
			const FVector2f EndNormal = NormalOf(Edge.Last(), Meeting);
			const FVector2f MeetingMiter = Miter(EndNormal, -Normal) * Fringe;
			for (int32 Index = 0; Index < Edge.Num(); ++Index)
			{
				const FVector2f Before = Index == 0 ? Normal : NormalOf(Edge[Index - 1], Edge[Index]);
				const FVector2f After = NormalOf(Edge[Index], Index + 1 < Edge.Num() ? Edge[Index + 1] : Meeting);
				const FVector2f Offset = Miter(Before, After) * Fringe;
				Out.Add({ { Edge[Index] + Offset, Edge[Index] - Offset, Meeting - MeetingMiter, Meeting + MeetingMiter }, Coverage, Side });
			}
			// The soft edge across the end.
			FRow Last = Out.Last();
			const FVector2f Along = (Meeting - Edge.Last()).GetSafeNormal();
			Out.Last().Points[1] -= Along * FMath::Max(FVector2f::DotProduct(Last.Points[1] - Last.Points[2], Along), 0.f);
			Last.Points[1] = Last.Points[0];
			Last.Points[2] = Last.Points[3];
			Last.Coverage = 0.f;
			Out.Add(Last);
		}
	}

	void AddOpenStroke(FContext& Context, const FPrismStrokeLayer& Stroke, const FMargin& SideWidths, float OuterShare)
	{
		const float Widths[4] = { SideWidths.Left, SideWidths.Top, SideWidths.Right, SideWidths.Bottom };
		// Inward it reaches the far side at most.
		float Inward[4];
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const bool bAcross = Side == Side_Left || Side == Side_Right;
			Inward[Side] = FMath::Min(Widths[Side] * (1.f - OuterShare), bAcross ? Context.Shape.GetSize().X : Context.Shape.GetSize().Y);
		}
		const FRoundedRect OuterRect = Context.Shape.Inset(-Widths[0] * OuterShare, -Widths[1] * OuterShare, -Widths[2] * OuterShare, -Widths[3] * OuterShare);
		const FRoundedRect InnerRect = Context.Shape.Inset(Inward[0], Inward[1], Inward[2], Inward[3]);
		float Fringe[4];
		for (int32 Side = 0; Side < 4; ++Side)
		{
			Fringe[Side] = FMath::Min(Context.HalfPixel, Widths[Side] * 0.5f);
		}

		const int32 CornerSegments = ComputeCornerSegments((OuterRect.GetMaxRadius() + Context.HalfPixel) * Context.PixelScale);
		FContour Outer, Inner;
		BuildContour(OuterRect, CornerSegments, nullptr, Outer);
		BuildContour(InnerRect, CornerSegments, nullptr, Inner);
		FContour Edges[4];
		BuildContour(OuterRect.Inset(-Fringe[0], -Fringe[1], -Fringe[2], -Fringe[3]), CornerSegments, nullptr, Edges[0]);
		BuildContour(OuterRect.Inset(Fringe[0], Fringe[1], Fringe[2], Fringe[3]), CornerSegments, nullptr, Edges[1]);
		BuildContour(InnerRect.Inset(-Fringe[0], -Fringe[1], -Fringe[2], -Fringe[3]), CornerSegments, nullptr, Edges[2]);
		BuildContour(InnerRect.Inset(Fringe[0], Fringe[1], Fringe[2], Fringe[3]), CornerSegments, nullptr, Edges[3]);

		const FEnds Ends{ Outer, Inner, InnerRect, CornerSegments, Context.HalfPixel };
		const auto AddEnd = [&](int32 Corner, int32 Side, int32 Step, FRows& Out)
		{
			if (InnerRect.Radii[Corner].IsZero())
			{
				AddCappedEnd(Ends, Corner, Side, Step, Widths[Side], Out);
			}
			else
			{
				AddTaperedEnd(Ends, Corner, Side, Step, Out);
			}
		};

		const bool bGradient = !Stroke.bPerSideColors && Stroke.Paint.Type != EPrismFillType::Solid && Stroke.Paint.Type != EPrismFillType::Image;
		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		FRows Rows, End;
		for (int32 Start = 0; Start < 4; ++Start)
		{
			if (Widths[SideBefore[Start]] > 0.f || Widths[SideAfter[Start]] <= 0.f)
			{
				continue;
			}
			Rows.Reset();
			End.Reset();
			AddEnd(Start, SideAfter[Start], -1, End);
			for (int32 Index = End.Num() - 1; Index >= 0; --Index)
			{
				Rows.Add(End[Index]);
			}
			for (int32 Corner = (Start + 1) % 4; ; Corner = (Corner + 1) % 4)
			{
				const int32 EdgeStart = Rows.Num() - 1;
				const bool bLast = Widths[SideAfter[Corner]] <= 0.f;
				if (bLast)
				{
					AddEnd(Corner, SideBefore[Corner], 1, Rows);
				}
				else
				{
					for (int32 Point = 0; Point <= CornerSegments; ++Point)
					{
						const int32 Index = Corner * (CornerSegments + 1) + Point;
						const int32 Side = Outer.Sides[Index];
						Rows.Add({ { Edges[0].Points[Index], Edges[1].Points[Index], Edges[2].Points[Index], Edges[3].Points[Index] },
							FMath::Min(1.f, Widths[Side] / (2.f * Context.HalfPixel)), Side });
					}
				}
				if (bGradient)
				{
					// Points on the straight part, close enough for the colours to follow the gradient.
					const FRow From = Rows[EdgeStart];
					const FRow To = Rows[EdgeStart + 1];
					const int32 NumPieces = FMath::Clamp(FMath::CeilToInt32(FVector2f::Distance(From.Points[1], To.Points[1]) * Context.PixelScale / 24.f), 1, 16);
					for (int32 Piece = 1; Piece < NumPieces; ++Piece)
					{
						const float Alpha = static_cast<float>(Piece) / static_cast<float>(NumPieces);
						FRow Between = From;
						for (int32 Rail = 0; Rail < 4; ++Rail)
						{
							Between.Points[Rail] = FMath::Lerp(From.Points[Rail], To.Points[Rail], Alpha);
						}
						Rows.Insert(Between, EdgeStart + Piece);
					}
				}
				if (bLast)
				{
					break;
				}
			}

			const SlateIndex Base = static_cast<SlateIndex>(Writer.Section.Vertices.Num());
			for (const FRow& Row : Rows)
			{
				for (int32 Rail = 0; Rail < 4; ++Rail)
				{
					FLinearColor Color = Stroke.bPerSideColors ? Stroke.SideColors[Row.Side] : Stroke.Paint.Evaluate(Row.Points[Rail], Context.Size);
					Color.A = Rail == 0 || Rail == 3 ? 0.f : Color.A * Context.Opacity * Row.Coverage;
					Writer.AddVertex(Row.Points[Rail], Color);
				}
			}
			for (int32 Row = 0; Row + 1 < Rows.Num(); ++Row)
			{
				for (int32 Rail = 0; Rail < 3; ++Rail)
				{
					const SlateIndex A = Base + static_cast<SlateIndex>(4 * Row + Rail);
					Writer.AddTriangle(A, A + 4, A + 5);
					Writer.AddTriangle(A, A + 5, A + 1);
				}
			}
		}
	}
}
