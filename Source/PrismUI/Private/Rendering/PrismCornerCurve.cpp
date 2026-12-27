#include "Rendering/PrismCornerCurve.h"

#include "Rendering/PrismShapeGeometry.h"

namespace PrismGeom
{
	namespace
	{
		/** The unit circle's quarter from the side the outline leaves to the one it arrives at. */
		FVector2f QuarterPoint(int32 Index, int32 Segments)
		{
			// Exact end points, so neighbouring straight edges are perfectly axis aligned.
			if (Index == 0)
			{
				return FVector2f(1.f, 0.f);
			}
			if (Index == Segments)
			{
				return FVector2f(0.f, 1.f);
			}
			const float Angle = UE_HALF_PI * static_cast<float>(Index) / static_cast<float>(Segments);
			return FVector2f(FMath::Cos(Angle), FMath::Sin(Angle));
		}

		/**
		 * The first half of a smoothed corner, Alpha 0 to 0.5: a bezier that eases out of the side over EaseAngle, then the
		 * circle's own arc. This is Figma's construction (its "Desperately seeking squircles" article): the arc stays where
		 * it is without smoothing, and the bezier has the arc's direction where they meet.
		 */
		FCornerPoint SmoothPoint(float Alpha, float EaseAngle)
		{
			FCornerPoint Point;
			Point.OnGrowth = FVector2f::ZeroVector;
			// The bezier gets more points than its share of the turn, closer together where it bends most (toward the arc).
			// Measured: the outline then strays 0.11 px at most, against 0.2 with points spaced evenly.
			const float EaseShare = 0.5f * FMath::Pow(EaseAngle / (UE_PI * 0.25f), 0.7f);
			if (Alpha >= EaseShare)
			{
				const float ArcAlpha = EaseShare < 0.5f ? (Alpha - EaseShare) / (0.5f - EaseShare) : 1.f;
				const float Angle = FMath::Lerp(EaseAngle, UE_PI * 0.25f, ArcAlpha);
				Point.OnReach = FVector2f(1.f, 1.f);
				Point.OnRadius = FVector2f(FMath::Cos(Angle) - 1.f, FMath::Sin(Angle) - 1.f);
				return Point;
			}

			// The bezier's handles lie on the side: two thirds, then all of the way (Reach - ArcShare * Radius) that the
			// curve has before the last handle, which has the length ToArc * Radius along the side.
			const float T = FMath::Pow(Alpha / EaseShare, 2.f / 3.f);
			const float T3 = T * T * T;
			const float ToArc = FMath::Tan(EaseAngle * 0.5f) * FMath::Cos(EaseAngle);
			const float ArcShare = 1.f - FMath::Sin(EaseAngle) + ToArc;
			const float Along = 2.f * FMath::Square(1.f - T) * T + 3.f * (1.f - T) * T * T + T3;
			Point.OnReach = FVector2f(1.f, Along);
			Point.OnRadius = FVector2f(-T3 * (1.f - FMath::Cos(EaseAngle)), T3 * ToArc - ArcShare * Along);
			return Point;
		}
	}

	void BuildCornerCurve(bool bCut, float Smoothing, int32 Segments, FCornerCurve& OutCurve)
	{
		OutCurve.SetNumUninitialized(Segments + 1);
		const float EaseAngle = UE_PI * 0.25f * FMath::Clamp(Smoothing, 0.f, 1.f);
		for (int32 Index = 0; Index <= Segments; ++Index)
		{
			FCornerPoint& Point = OutCurve[Index];
			const FVector2f Quarter = QuarterPoint(Index, Segments);
			if (bCut)
			{
				const float Alpha = static_cast<float>(Index) / static_cast<float>(Segments);
				Point = { FVector2f(1.f - Alpha, Alpha), FVector2f::ZeroVector, Quarter };
			}
			else if (EaseAngle <= UE_KINDA_SMALL_NUMBER)
			{
				Point = { Quarter, FVector2f::ZeroVector, FVector2f::ZeroVector };
			}
			else if (Index * 2 <= Segments)
			{
				Point = SmoothPoint(static_cast<float>(Index) / static_cast<float>(Segments), EaseAngle);
			}
			else
			{
				// The second half is the first one seen from the other side.
				const FCornerPoint& Mirror = OutCurve[Segments - Index];
				Point = { FVector2f(Mirror.OnReach.Y, Mirror.OnReach.X), FVector2f(Mirror.OnRadius.Y, Mirror.OnRadius.X), FVector2f::ZeroVector };
			}
		}
	}

	FVector2f InsetCutLegs(FVector2f Legs, float AmountX, float AmountY)
	{
		if (Legs.X <= 0.f || Legs.Y <= 0.f)
		{
			return FVector2f::ZeroVector;
		}
		// Where the moved cut meets a moved side: the mitre of two lines that both moved by that side's amount.
		const float Slope = FMath::Atan2(Legs.Y, Legs.X);
		const FVector2f Result(
			Legs.X + AmountY * FMath::Tan(Slope * 0.5f) - AmountX,
			Legs.Y + AmountX * FMath::Tan((UE_HALF_PI - Slope) * 0.5f) - AmountY);
		return (Result.X <= 0.f || Result.Y <= 0.f) ? FVector2f::ZeroVector : Result;
	}

	float BlurredCutCoverage(FVector2f Point, FVector2f Legs, float Sigma)
	{
		// A gaussian is gone after three standard deviations.
		const float Reach = 3.f * Sigma;
		const float From = FMath::Max(0.f, Point.X - Reach);
		const float To = FMath::Min(Legs.X, Point.X + Reach);
		if (To <= From || Point.Y < -Reach || Point.Y > Legs.Y + Reach)
		{
			return 0.f;
		}

		// Exact across the triangle's columns, six-point Gauss-Legendre over them: within 0.3 % of the true integral.
		constexpr float Nodes[3] = { 0.2386192f, 0.6612094f, 0.9324695f };
		constexpr float Weights[3] = { 0.4679139f, 0.3607616f, 0.1713245f };
		const float Middle = (From + To) * 0.5f;
		const float Half = (To - From) * 0.5f;
		const float Below = GaussianCdf(-Point.Y / Sigma);
		float Sum = 0.f;
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const float X = Middle + (Index % 2 == 0 ? Half : -Half) * Nodes[Index / 2];
			const float Offset = (X - Point.X) / Sigma;
			const float Top = Legs.Y * (1.f - X / Legs.X);
			Sum += Weights[Index / 2] * FMath::Exp(-0.5f * Offset * Offset) * (GaussianCdf((Top - Point.Y) / Sigma) - Below);
		}
		constexpr float InvSqrtTwoPi = 0.3989423f;
		return Sum * Half * InvSqrtTwoPi / Sigma;
	}
}
