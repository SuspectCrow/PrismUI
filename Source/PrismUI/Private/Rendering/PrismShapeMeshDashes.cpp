#include "Algo/BinarySearch.h"
#include "Rendering/PrismPath.h"
#include "Rendering/PrismShapeGeometry.h"
#include "Rendering/PrismShapeMeshWriter.h"

using namespace PrismGeom;

/**
 * Dashed strokes: pieces of the solid stroke, one for each dash. A dash fills the solid stroke from its outer to its inner
 * outline, so it follows a rounded corner on the outside however thick the stroke is.
 *
 * Every square corner and both ends of every cut have a dash centred on them, so no corner falls into a gap; the dashes
 * between two of them are spread evenly. A shape without such corners has one centred on the middle of its top side, which
 * makes the left and the right half alike.
 */
namespace PrismMeshBuild
{
	namespace
	{
		/** Keeps a tiny dash on a large shape from filling memory: longer dashes instead of more. */
		constexpr int32 MaxDashesPerSection = 1024;
		/** Two corners closer than this share of the stroke's width are one: the tip where two cuts meet is blunt on the outside. */
		constexpr float SameCornerShare = 0.5f;
		/** The length of a dash that is only its two round caps. */
		constexpr float DotLength = 0.01f;

		/** The solid stroke: pairs of points across it, and the line half way between them that the dashes are measured on. */
		struct FBand
		{
			TArray<FVector2f> Outer;
			TArray<FVector2f> Inner;
			PrismPath::FPath Middle;
			/** Where along the middle a dash has to be centred, in order. */
			TArray<float, TInlineAllocator<8>> Anchors;

			/** The two points across the stroke at a distance along its middle. */
			void At(float Distance, FVector2f& OutOuter, FVector2f& OutInner) const
			{
				const float Length = Middle.Length;
				Distance = FMath::Fmod(Distance, Length);
				Distance = Distance < 0.f ? Distance + Length : Distance;
				const int32 Index = FMath::Clamp(Algo::UpperBound(Middle.Distances, Distance) - 1, 0, Middle.Distances.Num() - 1);
				const int32 Next = (Index + 1) % Middle.Distances.Num();
				const float From = Middle.Distances[Index];
				const float To = Next == 0 ? Length : Middle.Distances[Next];
				const float Alpha = To > From ? FMath::Clamp((Distance - From) / (To - From), 0.f, 1.f) : 0.f;
				OutOuter = FMath::Lerp(Outer[Index], Outer[Next], Alpha);
				OutInner = FMath::Lerp(Inner[Index], Inner[Next], Alpha);
			}
		};

		/** The way the outline runs before and after each corner, clockwise from the top-left one. */
		const FVector2f Directions[5] = { FVector2f(0.f, -1.f), FVector2f(1.f, 0.f), FVector2f(0.f, 1.f), FVector2f(-1.f, 0.f), FVector2f(0.f, -1.f) };

		FVector2f GetCorner(const FRoundedRect& Rect, int32 Corner)
		{
			return FVector2f(Corner == 0 || Corner == 3 ? Rect.Min.X : Rect.Max.X, Corner < 2 ? Rect.Min.Y : Rect.Max.Y);
		}

		void MakeBand(const FRoundedRect& OuterRect, const FRoundedRect& InnerRect, int32 CornerSegments, float SameCorner, FBand& Out)
		{
			FContour Outer, Inner;
			BuildContour(OuterRect, CornerSegments, nullptr, Outer);
			BuildContour(InnerRect, CornerSegments, nullptr, Inner);

			const auto Add = [&Out](FVector2f OuterPoint, FVector2f InnerPoint)
			{
				const FVector2f Point = (OuterPoint + InnerPoint) * 0.5f;
				if (Out.Middle.Points.IsEmpty() || FVector2f::Distance(Out.Middle.Points.Last(), Point) > SamePoint)
				{
					Out.Outer.Add(OuterPoint);
					Out.Inner.Add(InnerPoint);
					Out.Middle.Points.Add(Point);
				}
				return Out.Middle.Points.Num() - 1;
			};

			TArray<int32, TInlineAllocator<8>> AnchorPoints;
			int32 TopStart = 0;
			int32 TopEnd = 0;
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				const int32 Base = Corner * (CornerSegments + 1);
				const bool bSquare = OuterRect.Radii[Corner].IsZero();
				// Each point of the outer outline goes with the one of the inner outline it faces. Where the inner outline is
				// square, or a cut shorter than the outer one, several go with the same point.
				const FVector2f OuterCorner = GetCorner(OuterRect, Corner);
				const FVector2f InnerCorner = GetCorner(InnerRect, Corner);
				const FVector2f InnerFirst = Inner.Points[Base];
				const FVector2f InnerLast = Inner.Points[Base + CornerSegments];
				const bool bInnerSquare = InnerRect.Radii[Corner].IsZero();
				const FVector2f Entry = Corner % 2 == 0 ? FVector2f(OuterCorner.X, InnerFirst.Y) : FVector2f(InnerFirst.X, OuterCorner.Y);
				const FVector2f Exit = Corner % 2 == 0 ? FVector2f(InnerLast.X, OuterCorner.Y) : FVector2f(OuterCorner.X, InnerLast.Y);
				const auto AddPair = [&](FVector2f Point, int32 Index)
				{
					return Add(Point, bInnerSquare
						? FVector2f(FMath::Clamp(Point.X, InnerRect.Min.X, InnerRect.Max.X), FMath::Clamp(Point.Y, InnerRect.Min.Y, InnerRect.Max.Y))
						: Inner.Points[Base + Index]);
				};
				int32 Start = INDEX_NONE;
				if (FVector2f::DotProduct(Outer.Points[Base] - Entry, Directions[Corner]) > SamePoint)
				{
					Start = AddPair(Entry, 0);
				}
				int32 First = INDEX_NONE;
				int32 Last = INDEX_NONE;
				for (int32 Point = 0; Point <= CornerSegments; ++Point)
				{
					const FVector2f To = Outer.Points[Base + Point];
					if (Point > 0 && bInnerSquare)
					{
						// Where the outer outline passes a line of the inner corner.
						const FVector2f From = Outer.Points[Base + Point - 1];
						float Cuts[2] = { 0.f, 0.f };
						for (int32 Axis = 0; Axis < 2; ++Axis)
						{
							const float Before = From[Axis] - InnerCorner[Axis];
							const float After = To[Axis] - InnerCorner[Axis];
							Cuts[Axis] = Before * After < 0.f ? Before / (Before - After) : 0.f;
						}
						for (const float Cut : { FMath::Min(Cuts[0], Cuts[1]), FMath::Max(Cuts[0], Cuts[1]) })
						{
							if (Cut > 0.f)
							{
								AddPair(FMath::Lerp(From, To, Cut), Point);
							}
						}
					}
					Last = AddPair(To, Point);
					First = Point == 0 ? Last : First;
				}
				Start = Start == INDEX_NONE ? First : Start;
				const int32 End = FVector2f::DotProduct(Exit - Outer.Points[Base + CornerSegments], Directions[Corner + 1]) > SamePoint ? AddPair(Exit, CornerSegments) : Last;
				if (bSquare)
				{
					AnchorPoints.AddUnique(First);
				}
				else if (OuterRect.Style.bCut)
				{
					AnchorPoints.AddUnique(First);
					AnchorPoints.AddUnique(Last);
				}
				TopStart = Corner == 0 ? End : TopStart;
				TopEnd = Corner == 1 ? Start : TopEnd;
			}

			Out.Middle.Finish(true);
			const auto DistanceAt = [&Out](int32 Point) { return Out.Middle.Distances[FMath::Min(Point, Out.Middle.Distances.Num() - 1)]; };
			for (const int32 Point : AnchorPoints)
			{
				const float Distance = DistanceAt(Point);
				if (Out.Anchors.IsEmpty() || Distance - Out.Anchors.Last() > SameCorner)
				{
					Out.Anchors.Add(Distance);
				}
				else
				{
					Out.Anchors.Last() = (Out.Anchors.Last() + Distance) * 0.5f;
				}
			}
			if (Out.Anchors.IsEmpty())
			{
				Out.Anchors.Add((DistanceAt(TopStart) + DistanceAt(TopEnd)) * 0.5f);
			}
			else if (Out.Anchors.Num() > 1 && Out.Anchors[0] + Out.Middle.Length - Out.Anchors.Last() <= SameCorner)
			{
				Out.Anchors[0] = (Out.Anchors[0] + Out.Anchors.Pop() - Out.Middle.Length) * 0.5f;
			}
		}
	}

	void AddDashedStroke(FContext& Context, const FPrismStrokeLayer& Stroke)
	{
		float Width = Stroke.Widths.Left;
		float OuterShare = 0.f;
		switch (Stroke.Alignment)
		{
		case EPrismStrokeAlignment::Center: OuterShare = 0.5f; break;
		case EPrismStrokeAlignment::Outside: OuterShare = 1.f; break;
		default: break;
		}
		const float InnerShare = 1.f - OuterShare;
		if (Context.Shape.Offset(Width * (OuterShare - 0.5f)).IsEmpty())
		{
			// As thick as the shape: there is no outline to walk along.
			FPrismStrokeLayer Solid = Stroke;
			Solid.Gap = 0.f;
			AddStroke(Context, Solid);
			return;
		}
		const FRoundedRect OuterRect = Context.Shape.Offset(Width * OuterShare);
		const FRoundedRect InnerRect = Context.Shape.Offset(-Width * InnerShare);
		// Thicker than half the shape, the two sides meet in the middle.
		Width = FMath::Min(Width, Width * OuterShare + Context.Shape.GetSize().GetMin() * 0.5f);

		FBand Band;
		MakeBand(OuterRect, InnerRect, OuterRect.Style.bCut ? 1 : ComputeCornerSegments(OuterRect.GetMaxRadius() * Context.PixelScale), Width * SameCornerShare, Band);
		const PrismPath::FPath& Path = Band.Middle;
		if (Path.Points.Num() < 3)
		{
			return;
		}

		// Per stretch between two anchors: how many dashes start in it, and the length each has there.
		const float Period = Stroke.Dash + Stroke.Gap;
		struct FSection
		{
			float Start;
			float Step;
			float HalfDash;
			int32 Num;
		};
		TArray<FSection, TInlineAllocator<8>> Sections;
		for (int32 Index = 0; Index < Band.Anchors.Num(); ++Index)
		{
			const float End = Index + 1 < Band.Anchors.Num() ? Band.Anchors[Index + 1] : Band.Anchors[0] + Path.Length;
			const float Length = End - Band.Anchors[Index];
			const int32 Num = FMath::Clamp(FMath::RoundToInt32(Length / Period), 1, MaxDashesPerSection);
			const float Step = Length / static_cast<float>(Num);
			Sections.Add({ Band.Anchors[Index], Step, FMath::Max(Stroke.Dash * Step / Period, DotLength) * 0.5f, Num });
		}

		const bool bGradient = !Stroke.bPerSideColors && Stroke.Paint.Type != EPrismFillType::Solid && Stroke.Paint.Type != EPrismFillType::Image;
		const float EdgeWidth = 2.f * Context.HalfPixel;
		PrismPath::FStrokeMesh Mesh;
		TArray<FVector2f> Points;
		// A dash is drawn as a straight line, X along the stroke and Y across it, and then bent onto the stroke.
		const auto AddDash = [&](float From, float To)
		{
			Points.Reset();
			Points.Add(FVector2f(From, 0.f));
			const auto AddPoint = [&](float Distance)
			{
				const float Before = Points.Last().X;
				const int32 NumPieces = bGradient ? FMath::Clamp(FMath::CeilToInt32((Distance - Before) * Context.PixelScale / 24.f), 1, 16) : 1;
				for (int32 Piece = 1; Piece <= NumPieces; ++Piece)
				{
					Points.Add(FVector2f(FMath::Lerp(Before, Distance, static_cast<float>(Piece) / static_cast<float>(NumPieces)), 0.f));
				}
			};
			const int32 Num = Path.Distances.Num();
			float Lap = FMath::FloorToFloat(From / Path.Length) * Path.Length;
			int32 Next = Algo::UpperBound(Path.Distances, From - Lap);
			while (true)
			{
				if (Next == Num)
				{
					Next = 0;
					Lap += Path.Length;
				}
				const float Distance = Path.Distances[Next] + Lap;
				if (Distance >= To - SamePoint)
				{
					break;
				}
				if (Distance > From + SamePoint)
				{
					AddPoint(Distance);
				}
				++Next;
			}
			AddPoint(To);

			const int32 FirstVertex = Mesh.NumVertices();
			PrismPath::Stroke(Points, false, Width, EdgeWidth, Stroke.bRoundCaps, Mesh, /*bSoftEnds*/ true);
			for (int32 Index = FirstVertex; Index < Mesh.NumVertices(); ++Index)
			{
				// What reaches past an end, a cap or a soft edge, goes straight on from there.
				FVector2f& Position = Mesh.Positions[Index];
				const float Distance = FMath::Clamp(Position.X, From, To);
				FVector2f Outer, Inner;
				Band.At(Distance, Outer, Inner);
				const FVector2f Across = Outer - Inner;
				const FVector2f Forward = FVector2f(-Across.Y, Across.X).GetSafeNormal();
				Position = (Outer + Inner) * 0.5f - Across * (Position.Y / Width) + Forward * (Position.X - Distance);
				// A cap that starts in a corner turns outward a little: it ends where the solid stroke does.
				const float Reach = Mesh.Alphas[Index] > 0.f ? -Context.HalfPixel : Context.HalfPixel;
				Position = FVector2f::Clamp(Position, OuterRect.Min - FVector2f(Reach), OuterRect.Max + FVector2f(Reach));
			}
		};
		for (int32 Index = 0; Index < Sections.Num(); ++Index)
		{
			const FSection& Section = Sections[Index];
			for (int32 Dash = 0; Dash < Section.Num; ++Dash)
			{
				// The first dash lies on the corner: its first half belongs to the stretch before.
				const float Before = Dash == 0 ? Sections[(Index + Sections.Num() - 1) % Sections.Num()].HalfDash : Section.HalfDash;
				const float Center = Section.Start + Section.Step * static_cast<float>(Dash);
				if (Before + Section.HalfDash <= DotLength * 1.01f)
				{
					// A dot stays a disc, on a corner too: all of its length lies after it, or its two caps would not make one.
					PrismPath::ExtractSubPath(Path, Center, Before + Section.HalfDash, Points);
					PrismPath::Stroke(Points, false, Width, EdgeWidth, Stroke.bRoundCaps, Mesh, /*bSoftEnds*/ true);
				}
				else
				{
					AddDash(Center - Before, Center + Section.HalfDash);
				}
			}
		}

		const auto SideAt = [&Context](FVector2f Point)
		{
			const FRoundedRect& Shape = Context.Shape;
			const float Distances[4] = { Point.X - Shape.Min.X, Point.Y - Shape.Min.Y, Shape.Max.X - Point.X, Shape.Max.Y - Point.Y };
			int32 Nearest = 0;
			for (int32 Side = 1; Side < 4; ++Side)
			{
				Nearest = Distances[Side] < Distances[Nearest] ? Side : Nearest;
			}
			return Nearest;
		};
		FWriter Writer(Context.Mesh.AcquireSection(nullptr, false));
		const SlateIndex Base = static_cast<SlateIndex>(Writer.Section.Vertices.Num());
		Writer.Section.Vertices.Reserve(Writer.Section.Vertices.Num() + Mesh.NumVertices());
		for (int32 Index = 0; Index < Mesh.NumVertices(); ++Index)
		{
			const FVector2f Point = Mesh.Positions[Index];
			FLinearColor Color = Stroke.bPerSideColors ? Stroke.SideColors[SideAt(Point)] : Stroke.Paint.Evaluate(Point, Context.Size);
			Color.A *= Context.Opacity * Mesh.Alphas[Index];
			Writer.AddVertex(Point, Color);
		}
		Writer.Section.Indices.Reserve(Writer.Section.Indices.Num() + Mesh.Indices.Num());
		for (const uint32 Index : Mesh.Indices)
		{
			Writer.Section.Indices.Add(Base + static_cast<SlateIndex>(Index));
		}
	}
}
