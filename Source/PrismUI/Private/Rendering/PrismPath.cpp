#include "Rendering/PrismPath.h"

#include "Algo/BinarySearch.h"

namespace PrismPathPrivate
{
	/** Points closer than this are one point: a zero-length side has no direction. */
	constexpr float SamePointDistance = 1.e-4f;
	constexpr int32 MinCircleSegments = 24;
	constexpr int32 MaxCircleSegments = 128;
	constexpr int32 MaxCornerSegments = 32;
	/** A mitre longer than this many half widths is cut there, so a very sharp corner does not spike. */
	constexpr float MiterLimit = 4.f;
	/** Round caps: the longest piece of their half circle, in soft-edge widths (device pixels). */
	constexpr float CapSegmentPixels = 2.f;
	constexpr int32 MinCapSegments = 4;
	constexpr int32 MaxCapSegments = 32;

	FVector2f Perpendicular(const FVector2f& Direction)
	{
		return FVector2f(-Direction.Y, Direction.X);
	}

	/** The point at a distance along the path; a closed path wraps, an open one stops at its ends. */
	FVector2f PointAt(const PrismPath::FPath& Path, float Distance, int32& OutSegment)
	{
		const int32 Num = Path.Points.Num();
		if (Path.bClosed)
		{
			Distance = FMath::Fmod(Distance, Path.Length);
			if (Distance < 0.f)
			{
				Distance += Path.Length;
			}
		}
		else
		{
			Distance = FMath::Clamp(Distance, 0.f, Path.Length);
		}
		// The last point whose distance is not past this one starts the side it lies on.
		int32 Segment = Algo::UpperBound(Path.Distances, Distance) - 1;
		const int32 LastSegment = Path.bClosed ? Num - 1 : Num - 2;
		Segment = FMath::Clamp(Segment, 0, LastSegment);
		OutSegment = Segment;
		const float SegmentStart = Path.Distances[Segment];
		const float SegmentEnd = Segment + 1 < Num ? Path.Distances[Segment + 1] : Path.Length;
		const FVector2f& From = Path.Points[Segment];
		const FVector2f& To = Path.Points[(Segment + 1) % Num];
		const float SideLength = SegmentEnd - SegmentStart;
		const float Alpha = SideLength > 0.f ? FMath::Clamp((Distance - SegmentStart) / SideLength, 0.f, 1.f) : 0.f;
		return FMath::Lerp(From, To, Alpha);
	}

	/** Adds the arc that rounds the corner B between sides coming from A and going to C. */
	void AddRoundedCorner(TArray<FVector2f>& Out, const FVector2f& A, const FVector2f& B, const FVector2f& C, float Radius, float MaxSegmentLength, FVector2f& OutFirst, FVector2f& OutLast)
	{
		const FVector2f ToA = A - B;
		const FVector2f ToC = C - B;
		const float LengthA = ToA.Size();
		const float LengthC = ToC.Size();
		OutFirst = OutLast = B;
		if (Radius <= 0.f || LengthA <= SamePointDistance || LengthC <= SamePointDistance)
		{
			Out.Add(B);
			return;
		}
		const FVector2f U = ToA / LengthA;
		const FVector2f V = ToC / LengthC;
		const float Angle = FMath::Acos(FMath::Clamp(FVector2f::DotProduct(U, V), -1.f, 1.f));
		if (Angle >= UE_PI - 1.e-3f || Angle <= 1.e-3f)
		{
			// A straight line or a turn back: nothing to round.
			Out.Add(B);
			return;
		}
		const float HalfTan = FMath::Tan(Angle * 0.5f);
		float Tangent = Radius / HalfTan;
		float FittedRadius = Radius;
		const float MaxTangent = FMath::Min(LengthA, LengthC) * 0.5f;
		if (Tangent > MaxTangent)
		{
			Tangent = MaxTangent;
			FittedRadius = Tangent * HalfTan;
		}
		const FVector2f Center = B + (U + V).GetSafeNormal() * (FittedRadius / FMath::Sin(Angle * 0.5f));
		const FVector2f Start = B + U * Tangent;
		const FVector2f End = B + V * Tangent;
		const float StartAngle = FMath::Atan2(Start.Y - Center.Y, Start.X - Center.X);
		float Sweep = FMath::Atan2(End.Y - Center.Y, End.X - Center.X) - StartAngle;
		Sweep = FMath::UnwindRadians(Sweep);
		const int32 Segments = FMath::Clamp(FMath::CeilToInt32(FMath::Abs(Sweep) * FittedRadius / FMath::Max(MaxSegmentLength, 0.1f)), 1, MaxCornerSegments);
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			const float Angle2 = StartAngle + Sweep * (static_cast<float>(Index) / Segments);
			Out.Add(Center + FVector2f(FMath::Cos(Angle2), FMath::Sin(Angle2)) * FittedRadius);
		}
		OutFirst = Start;
		OutLast = End;
	}
}

void PrismPath::FPath::Reset()
{
	Points.Reset();
	Distances.Reset();
	bClosed = false;
	Length = 0.f;
}

void PrismPath::FPath::Finish(bool bInClosed)
{
	using namespace PrismPathPrivate;

	bClosed = bInClosed;
	int32 Kept = 0;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		if (Kept == 0 || FVector2f::Distance(Points[Index], Points[Kept - 1]) > SamePointDistance)
		{
			Points[Kept++] = Points[Index];
		}
	}
	Points.SetNum(Kept, EAllowShrinking::No);
	if (bClosed && Points.Num() > 1 && FVector2f::Distance(Points.Last(), Points[0]) <= SamePointDistance)
	{
		Points.Pop(EAllowShrinking::No);
	}

	Distances.SetNumUninitialized(Points.Num(), EAllowShrinking::No);
	float Total = 0.f;
	for (int32 Index = 0; Index < Points.Num(); ++Index)
	{
		Distances[Index] = Total;
		if (Index + 1 < Points.Num())
		{
			Total += FVector2f::Distance(Points[Index], Points[Index + 1]);
		}
	}
	if (bClosed && Points.Num() > 1)
	{
		Total += FVector2f::Distance(Points.Last(), Points[0]);
	}
	Length = Points.Num() > 1 ? Total : 0.f;
}

void PrismPath::MakeCircle(FPath& Out, FVector2f Center, float Radius, float StartAngle, float MaxSegmentLength)
{
	using namespace PrismPathPrivate;

	Out.Reset();
	if (Radius <= 0.f)
	{
		Out.Finish(true);
		return;
	}
	const int32 Segments = FMath::Clamp(FMath::CeilToInt32(UE_TWO_PI * Radius / FMath::Max(MaxSegmentLength, 0.1f)), MinCircleSegments, MaxCircleSegments);
	Out.Points.Reserve(Segments);
	for (int32 Index = 0; Index < Segments; ++Index)
	{
		const float Angle = StartAngle + UE_TWO_PI * (static_cast<float>(Index) / Segments);
		Out.Points.Add(Center + FVector2f(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
	}
	Out.Finish(true);
}

void PrismPath::MakeRoundedPolygon(FPath& Out, TConstArrayView<FVector2f> Corners, float CornerRadius, float MaxSegmentLength)
{
	using namespace PrismPathPrivate;

	Out.Reset();
	const int32 Num = Corners.Num();
	if (Num < 3)
	{
		Out.Finish(true);
		return;
	}
	TArray<FVector2f> Arcs;
	Arcs.Reserve(Num * 4);
	FVector2f FirstTangent = Corners[0];
	FVector2f LastTangent = Corners[Num - 1];
	for (int32 Index = 0; Index < Num; ++Index)
	{
		FVector2f First, Last;
		AddRoundedCorner(Arcs, Corners[(Index + Num - 1) % Num], Corners[Index], Corners[(Index + 1) % Num], CornerRadius, MaxSegmentLength, First, Last);
		if (Index == 0)
		{
			FirstTangent = First;
		}
		if (Index == Num - 1)
		{
			LastTangent = Last;
		}
	}
	// Start half way along the straight part of the side from the last corner to the first.
	Out.Points.Reserve(Arcs.Num() + 1);
	Out.Points.Add((LastTangent + FirstTangent) * 0.5f);
	Out.Points.Append(Arcs);
	Out.Finish(true);
}

void PrismPath::MakePolygonCorners(TArray<FVector2f>& Out, FVector2f Center, FVector2f Size, int32 Sides, float RotationDegrees)
{
	Out.Reset();
	Sides = FMath::Max(Sides, 3);
	const FVector2f Half = Size * 0.5f;
	for (int32 Index = 0; Index < Sides; ++Index)
	{
		const float Angle = FMath::DegreesToRadians(-90.f + RotationDegrees + 360.f * Index / Sides);
		Out.Add(Center + FVector2f(FMath::Cos(Angle) * Half.X, FMath::Sin(Angle) * Half.Y));
	}
}

void PrismPath::MakeLine(FPath& Out, FVector2f From, FVector2f To)
{
	Out.Reset();
	Out.Points.Add(From);
	Out.Points.Add(To);
	Out.Finish(false);
}

void PrismPath::ExtractSubPath(const FPath& Path, float StartDistance, float Length, TArray<FVector2f>& Out)
{
	using namespace PrismPathPrivate;

	Out.Reset();
	const int32 Num = Path.Points.Num();
	if (Num < 2 || Path.Length <= 0.f || Length <= 0.f)
	{
		return;
	}

	float Start = StartDistance;
	float End = StartDistance + FMath::Min(Length, Path.Length);
	if (Path.bClosed)
	{
		Start = FMath::Fmod(Start, Path.Length);
		if (Start < 0.f)
		{
			Start += Path.Length;
		}
		End = Start + FMath::Min(Length, Path.Length);
	}
	else
	{
		Start = FMath::Max(StartDistance, 0.f);
		End = FMath::Min(StartDistance + Length, Path.Length);
		if (End <= Start)
		{
			return;
		}
	}

	int32 Segment = 0;
	Out.Add(PointAt(Path, Start, Segment));
	// Every point strictly inside the part, counting a closed path's points again after the wrap.
	for (int32 Next = Segment + 1; ; ++Next)
	{
		if (!Path.bClosed && Next >= Num)
		{
			break;
		}
		const int32 Laps = Next / Num;
		const float Distance = Path.Distances[Next % Num] + Laps * Path.Length;
		if (Distance >= End)
		{
			break;
		}
		Out.Add(Path.Points[Next % Num]);
	}
	int32 EndSegment = 0;
	Out.Add(PointAt(Path, End, EndSegment));
}

void PrismPath::FStrokeMesh::Reset()
{
	Positions.Reset();
	Alphas.Reset();
	Indices.Reset();
}

void PrismPath::Stroke(TConstArrayView<FVector2f> InPoints, bool bClosed, float Width, float EdgeWidth, bool bRoundCaps, FStrokeMesh& Out, bool bSoftEnds)
{
	using namespace PrismPathPrivate;

	if (Width <= 0.f || EdgeWidth <= 0.f)
	{
		return;
	}
	// Reused between calls, so a spinner's frame allocates nothing once it has run.
	static thread_local TArray<FVector2f> Points;
	Points.Reset();
	for (const FVector2f& Point : InPoints)
	{
		if (Points.Num() == 0 || FVector2f::Distance(Point, Points.Last()) > SamePointDistance)
		{
			Points.Add(Point);
		}
	}
	if (bClosed && Points.Num() > 2 && FVector2f::Distance(Points.Last(), Points[0]) <= SamePointDistance)
	{
		Points.Pop(EAllowShrinking::No);
	}
	const int32 Num = Points.Num();
	if (Num < 2 || (bClosed && Num < 3))
	{
		return;
	}

	const float Half = Width * 0.5f;
	const float Inner = FMath::Max(Half - EdgeWidth * 0.5f, 0.f);
	const float Outer = Half + EdgeWidth * 0.5f;
	// A line thinner than a pixel fades instead of thinning further.
	const float Coverage = FMath::Min(Width / EdgeWidth, 1.f);

	const auto Direction = [](const FVector2f& From, const FVector2f& To)
	{
		return (To - From).GetSafeNormal();
	};

	const uint32 Base = static_cast<uint32>(Out.Positions.Num());
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const bool bHasPrevious = bClosed || Index > 0;
		const bool bHasNext = bClosed || Index + 1 < Num;
		const FVector2f In = bHasPrevious ? Direction(Points[(Index + Num - 1) % Num], Points[Index]) : Direction(Points[0], Points[1]);
		const FVector2f OutDir = bHasNext ? Direction(Points[Index], Points[(Index + 1) % Num]) : In;
		const FVector2f NormalIn = Perpendicular(In);
		const FVector2f NormalOut = Perpendicular(OutDir);
		FVector2f Miter = (NormalIn + NormalOut).GetSafeNormal();
		if (Miter.IsNearlyZero())
		{
			Miter = NormalIn;
		}
		const float Scale = 1.f / FMath::Max(FVector2f::DotProduct(Miter, NormalIn), 1.f / MiterLimit);
		const FVector2f& P = Points[Index];
		Out.Positions.Add(P - Miter * (Outer * Scale));
		Out.Positions.Add(P - Miter * (Inner * Scale));
		Out.Positions.Add(P + Miter * (Inner * Scale));
		Out.Positions.Add(P + Miter * (Outer * Scale));
		Out.Alphas.Add(0.f);
		Out.Alphas.Add(Coverage);
		Out.Alphas.Add(Coverage);
		Out.Alphas.Add(0.f);
	}

	const int32 NumSides = bClosed ? Num : Num - 1;
	for (int32 Side = 0; Side < NumSides; ++Side)
	{
		const uint32 A = Base + 4 * Side;
		const uint32 B = Base + 4 * ((Side + 1) % Num);
		for (uint32 Rail = 0; Rail < 3; ++Rail)
		{
			Out.Indices.Append({ A + Rail, A + Rail + 1, B + Rail + 1, A + Rail, B + Rail + 1, B + Rail });
		}
	}

	if (bClosed)
	{
		return;
	}
	if (!bRoundCaps)
	{
		if (bSoftEnds)
		{
			// Full coverage stops half a soft edge before the end and is gone half of one after it.
			const auto SoftenEnd = [&](int32 End, int32 Neighbour)
			{
				const float Side = FVector2f::Distance(Points[End], Points[Neighbour]);
				const FVector2f Outward = Direction(Points[Neighbour], Points[End]);
				const float Reach = FMath::Min(EdgeWidth * 0.5f, Side * 0.5f);
				const uint32 Row = Base + 4 * End;
				const uint32 Clear = static_cast<uint32>(Out.Positions.Num());
				for (uint32 Rail = 0; Rail < 4; ++Rail)
				{
					const FVector2f Position = Out.Positions[Row + Rail];
					Out.Positions[Row + Rail] = Position - Outward * Reach;
					Out.Positions.Add(Position + Outward * Reach);
					Out.Alphas.Add(0.f);
				}
				for (uint32 Rail = 0; Rail < 3; ++Rail)
				{
					Out.Indices.Append({ Row + Rail, Row + Rail + 1, Clear + Rail + 1, Row + Rail, Clear + Rail + 1, Clear + Rail });
				}
			};
			SoftenEnd(0, 1);
			SoftenEnd(Num - 1, Num - 2);
		}
		return;
	}
	// A half disc past each end: a centre, an inner half circle at full coverage and an outer one at none.
	const int32 CapSegments = FMath::Clamp(FMath::CeilToInt32(UE_PI * Outer / (EdgeWidth * CapSegmentPixels)), MinCapSegments, MaxCapSegments);
	const auto AddCap = [&Out, Inner, Outer, Coverage, CapSegments](const FVector2f& End, const FVector2f& Outward)
	{
		const FVector2f Normal = Perpendicular(Outward);
		const uint32 Center = static_cast<uint32>(Out.Positions.Num());
		Out.Positions.Add(End);
		Out.Alphas.Add(Coverage);
		for (int32 Index = 0; Index <= CapSegments; ++Index)
		{
			const float Angle = UE_PI * (static_cast<float>(Index) / CapSegments);
			const FVector2f Dir = Normal * FMath::Cos(Angle) + Outward * FMath::Sin(Angle);
			Out.Positions.Add(End + Dir * Inner);
			Out.Positions.Add(End + Dir * Outer);
			Out.Alphas.Add(Coverage);
			Out.Alphas.Add(0.f);
		}
		for (int32 Index = 0; Index < CapSegments; ++Index)
		{
			const uint32 InnerA = Center + 1 + 2 * Index;
			const uint32 OuterA = InnerA + 1;
			const uint32 InnerB = InnerA + 2;
			const uint32 OuterB = InnerA + 3;
			Out.Indices.Append({ Center, InnerA, InnerB, InnerA, OuterA, OuterB, InnerA, OuterB, InnerB });
		}
	};
	AddCap(Points[0], -Direction(Points[0], Points[1]));
	AddCap(Points[Num - 1], Direction(Points[Num - 2], Points[Num - 1]));
}
