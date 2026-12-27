#include "Rendering/PrismShapeGeometry.h"

namespace PrismGeom
{
	namespace
	{
		/** Radius after a side moved inward by Amount. Sharp stays sharp; a radius never becomes negative. */
		float AdjustRadius(float Radius, float Amount)
		{
			return Radius <= 0.f ? 0.f : FMath::Max(0.f, Radius - Amount);
		}

		FVector2f AdjustCorner(FVector2f Radii, float AmountX, float AmountY)
		{
			const FVector2f Result(AdjustRadius(Radii.X, AmountX), AdjustRadius(Radii.Y, AmountY));
			// An ellipse with one zero axis is a line: treat it as a sharp corner.
			return (Result.X <= 0.f || Result.Y <= 0.f) ? FVector2f::ZeroVector : Result;
		}
	}

	FRoundedRect FRoundedRect::Make(FVector2f Size, const FVector4f& CornerRadii, const FCornerStyle& InStyle)
	{
		FRoundedRect Rect;
		Rect.Style = InStyle;
		Rect.Min = FVector2f::ZeroVector;
		Rect.Max = FVector2f(FMath::Max(Size.X, 0.f), FMath::Max(Size.Y, 0.f));
		Rect.Radii[0] = FVector2f(FMath::Max(CornerRadii.X, 0.f));
		Rect.Radii[1] = FVector2f(FMath::Max(CornerRadii.Y, 0.f));
		Rect.Radii[2] = FVector2f(FMath::Max(CornerRadii.Z, 0.f));
		Rect.Radii[3] = FVector2f(FMath::Max(CornerRadii.W, 0.f));
		Rect.FitRadii();
		if (!InStyle.bCut && InStyle.Smoothing > 0.f)
		{
			Rect.FitSmoothing();
		}
		return Rect;
	}

	void FRoundedRect::FitRadii()
	{
		const FVector2f Size = GetSize();
		float Factor = 1.f;
		const auto Limit = [&Factor](float Available, float Needed)
		{
			if (Needed > Available && Needed > 0.f)
			{
				Factor = FMath::Min(Factor, FMath::Max(Available, 0.f) / Needed);
			}
		};
		Limit(Size.X, Radii[0].X + Easing[0] + Radii[1].X + Easing[1]);
		Limit(Size.X, Radii[3].X + Easing[3] + Radii[2].X + Easing[2]);
		Limit(Size.Y, Radii[0].Y + Easing[0] + Radii[3].Y + Easing[3]);
		Limit(Size.Y, Radii[1].Y + Easing[1] + Radii[2].Y + Easing[2]);
		if (Factor < 1.f)
		{
			for (int32 Corner = 0; Corner < 4; ++Corner)
			{
				Radii[Corner] *= Factor;
				Easing[Corner] *= Factor;
			}
		}
	}

	void FRoundedRect::FitSmoothing()
	{
		// Every corner asks for Smoothing times its radius more of both its sides. Where two of them ask for more than the
		// side has left, both get the same share of what they asked for.
		const float Wanted = FMath::Clamp(Style.Smoothing, 0.f, 1.f);
		const FVector2f Size = GetSize();
		float Share[4] = { 1.f, 1.f, 1.f, 1.f };
		for (int32 A = 0; A < 4; ++A)
		{
			const int32 B = (A + 1) % 4;
			const float Length = A % 2 == 0 ? Size.X : Size.Y;
			const float Both = Radii[A].X + Radii[B].X;
			const float Room = FMath::Max(Length - Both, 0.f);
			if (Both * Wanted > Room)
			{
				const float SideShare = Room / (Both * Wanted);
				Share[A] = FMath::Min(Share[A], SideShare);
				Share[B] = FMath::Min(Share[B], SideShare);
			}
		}
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			Smoothing[Corner] = Wanted * Share[Corner];
			Easing[Corner] = Radii[Corner].X * Smoothing[Corner];
		}
	}

	void FRoundedRect::FitCuts()
	{
		const auto Fit = [this](int32 A, int32 B, int32 Along, float& Side, float Inward)
		{
			const int32 Across = 1 - Along;
			const float Overflow = Radii[A][Along] + Radii[B][Along] - GetSize()[Along];
			if (Overflow <= 0.f)
			{
				return;
			}
			// How much shorter each cut gets along the side for every unit the side moves in.
			const float SlopeA = Radii[A][Across] > 0.f ? Radii[A][Along] / Radii[A][Across] : 0.f;
			const float SlopeB = Radii[B][Across] > 0.f ? Radii[B][Along] / Radii[B][Across] : 0.f;
			if (SlopeA + SlopeB <= UE_SMALL_NUMBER)
			{
				return;
			}
			const float Move = FMath::Min(Overflow / (SlopeA + SlopeB), GetSize()[Across]);
			Side += Inward * Move;
			for (const TPair<int32, float>& Cut : { MakeTuple(A, SlopeA), MakeTuple(B, SlopeB) })
			{
				FVector2f& Legs = Radii[Cut.Key];
				Legs[Across] -= Move;
				Legs[Along] -= Move * Cut.Value;
				if (Legs.X <= 0.f || Legs.Y <= 0.f)
				{
					Legs = FVector2f::ZeroVector;
				}
			}
		};
		Fit(0, 3, 1, Min.X, 1.f);
		Fit(1, 2, 1, Max.X, -1.f);
		Fit(0, 1, 0, Min.Y, 1.f);
		Fit(3, 2, 0, Max.Y, -1.f);
	}

	FRoundedRect FRoundedRect::Inset(float Left, float Top, float Right, float Bottom) const
	{
		FRoundedRect Result;
		Result.Style = Style;
		Result.Min = FVector2f(Min.X + Left, Min.Y + Top);
		Result.Max = FVector2f(Max.X - Right, Max.Y - Bottom);
		if (Result.Min.X > Result.Max.X)
		{
			Result.Min.X = Result.Max.X = (Result.Min.X + Result.Max.X) * 0.5f;
		}
		if (Result.Min.Y > Result.Max.Y)
		{
			Result.Min.Y = Result.Max.Y = (Result.Min.Y + Result.Max.Y) * 0.5f;
		}
		const FVector2f Amounts[4] = { FVector2f(Left, Top), FVector2f(Right, Top), FVector2f(Right, Bottom), FVector2f(Left, Bottom) };
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			const FVector2f Amount = Amounts[Corner];
			Result.Radii[Corner] = Style.bCut ? InsetCutLegs(Radii[Corner], Amount.X, Amount.Y) : AdjustCorner(Radii[Corner], Amount.X, Amount.Y);
			// Radius and reach move by the same amount, so what is between them stays. A sharp corner has none.
			if (Result.Radii[Corner].X > 0.f)
			{
				Result.Easing[Corner] = Easing[Corner];
				Result.Smoothing[Corner] = Smoothing[Corner];
			}
		}
		if (Style.bCut)
		{
			Result.FitCuts();
		}
		Result.FitRadii();
		return Result;
	}

	FRoundedRect FRoundedRect::GrowRounded(float Left, float Top, float Right, float Bottom, float MaxCornerGrowth) const
	{
		Left = FMath::Max(Left, 0.f);
		Top = FMath::Max(Top, 0.f);
		Right = FMath::Max(Right, 0.f);
		Bottom = FMath::Max(Bottom, 0.f);

		// A corner radius grows by no more than its two sides moved. Growing it further would pull the arc back
		// inside the shape it is supposed to surround.
		const float CornerLeft = FMath::Min(Left, MaxCornerGrowth);
		const float CornerTop = FMath::Min(Top, MaxCornerGrowth);
		const float CornerRight = FMath::Min(Right, MaxCornerGrowth);
		const float CornerBottom = FMath::Min(Bottom, MaxCornerGrowth);

		FRoundedRect Result = *this;
		Result.Min = FVector2f(Min.X - Left, Min.Y - Top);
		Result.Max = FVector2f(Max.X + Right, Max.Y + Bottom);
		FVector2f* const Grown = Style.bCut ? Result.Growth : Result.Radii;
		Grown[0] += FVector2f(CornerLeft, CornerTop);
		Grown[1] += FVector2f(CornerRight, CornerTop);
		Grown[2] += FVector2f(CornerRight, CornerBottom);
		Grown[3] += FVector2f(CornerLeft, CornerBottom);
		return Result;
	}

	FRoundedRect FRoundedRect::Translated(FVector2f Delta) const
	{
		FRoundedRect Result = *this;
		Result.Min += Delta;
		Result.Max += Delta;
		return Result;
	}

	float FRoundedRect::GetMaxRadius() const
	{
		float MaxRadius = 0.f;
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			const FVector2f Reach = GetReach(Corner);
			MaxRadius = FMath::Max3(MaxRadius, Reach.X, Reach.Y);
		}
		return MaxRadius;
	}

	float FRoundedRect::SignedDistance(FVector2f Point) const
	{
		const FVector2f HalfSize = GetSize() * 0.5f;
		const FVector2f Local = Point - GetCenter();
		const float Radius = Local.X < 0.f
			? (Local.Y < 0.f ? Radii[0].X : Radii[3].X)
			: (Local.Y < 0.f ? Radii[1].X : Radii[2].X);
		const FVector2f Delta(FMath::Abs(Local.X) - HalfSize.X + Radius, FMath::Abs(Local.Y) - HalfSize.Y + Radius);
		const float Outside = FVector2f(FMath::Max(Delta.X, 0.f), FMath::Max(Delta.Y, 0.f)).Size();
		const float Inside = FMath::Min(FMath::Max(Delta.X, Delta.Y), 0.f);
		return Outside + Inside - Radius;
	}

	void FEdgeSubdivision::AddUnique(int32 Edge, float Param)
	{
		if (Param <= 0.001f || Param >= 0.999f)
		{
			return;
		}
		for (const float Existing : Params[Edge])
		{
			if (FMath::IsNearlyEqual(Existing, Param, 0.001f))
			{
				return;
			}
		}
		Params[Edge].Add(Param);
	}

	void FEdgeSubdivision::AddHardCut(int32 Edge, float Param, float Gap)
	{
		if (Param - Gap <= 0.f || Param + Gap >= 1.f)
		{
			return;
		}
		Params[Edge].Add(Param - Gap * 0.5f);
		Params[Edge].Add(Param + Gap * 0.5f);
	}

	void FEdgeSubdivision::Sort()
	{
		for (auto& EdgeParams : Params)
		{
			EdgeParams.Sort();
		}
	}

	void GetStraightEdge(const FRoundedRect& Rect, int32 Edge, FVector2f& OutStart, FVector2f& OutEnd)
	{
		switch (Edge)
		{
		case 0: // top: end of the top-left arc to the start of the top-right arc
			OutStart = FVector2f(Rect.Min.X + Rect.GetReach(0).X, Rect.Min.Y);
			OutEnd = FVector2f(Rect.Max.X - Rect.GetReach(1).X, Rect.Min.Y);
			break;
		case 1: // right
			OutStart = FVector2f(Rect.Max.X, Rect.Min.Y + Rect.GetReach(1).Y);
			OutEnd = FVector2f(Rect.Max.X, Rect.Max.Y - Rect.GetReach(2).Y);
			break;
		case 2: // bottom
			OutStart = FVector2f(Rect.Max.X - Rect.GetReach(2).X, Rect.Max.Y);
			OutEnd = FVector2f(Rect.Min.X + Rect.GetReach(3).X, Rect.Max.Y);
			break;
		default: // left
			OutStart = FVector2f(Rect.Min.X, Rect.Max.Y - Rect.GetReach(3).Y);
			OutEnd = FVector2f(Rect.Min.X, Rect.Min.Y + Rect.GetReach(0).Y);
			break;
		}
	}

	void BuildContour(const FRoundedRect& Rect, int32 CornerSegments, const FEdgeSubdivision* Subdivision, FContour& OutContour)
	{
		CornerSegments = FMath::Clamp(CornerSegments, 1, 64);

		// Shared by the four corners (each corner is this table rotated by 90 degrees) unless their smoothing differs.
		FCornerCurve Curve;
		BuildCornerCurve(Rect.Style.bCut, Rect.Smoothing[0], CornerSegments, Curve);

		const int32 NumPoints = 4 * (CornerSegments + 1) + (Subdivision ? Subdivision->Num() : 0);
		OutContour.Points.Reset(NumPoints);
		OutContour.Sides.Reset(NumPoints);

		const FVector2f Centers[4] =
		{
			FVector2f(Rect.Min.X + Rect.GetReach(0).X, Rect.Min.Y + Rect.GetReach(0).Y),
			FVector2f(Rect.Max.X - Rect.GetReach(1).X, Rect.Min.Y + Rect.GetReach(1).Y),
			FVector2f(Rect.Max.X - Rect.GetReach(2).X, Rect.Max.Y - Rect.GetReach(2).Y),
			FVector2f(Rect.Min.X + Rect.GetReach(3).X, Rect.Max.Y - Rect.GetReach(3).Y)
		};
		// The side a corner's arc leaves and the side it arrives at, walking clockwise from the top-left corner.
		const uint8 SideBefore[4] = { Side_Left, Side_Top, Side_Right, Side_Bottom };
		const uint8 SideAfter[4] = { Side_Top, Side_Right, Side_Bottom, Side_Left };

		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			if (Corner > 0 && Rect.Smoothing[Corner] != Rect.Smoothing[Corner - 1])
			{
				BuildCornerCurve(Rect.Style.bCut, Rect.Smoothing[Corner], CornerSegments, Curve);
			}
			// The curve counts from the side the outline leaves: a vertical one at corners 0 and 2, a horizontal one at 1 and 3.
			const auto InCurveOrder = [Corner](FVector2f Value) { return Corner % 2 == 0 ? Value : FVector2f(Value.Y, Value.X); };
			const FVector2f Reach = InCurveOrder(Rect.Radii[Corner] + FVector2f(Rect.Easing[Corner]));
			const FVector2f Radius = InCurveOrder(Rect.Radii[Corner]);
			const FVector2f Growth = InCurveOrder(Rect.Growth[Corner]);
			for (int32 Index = 0; Index <= CornerSegments; ++Index)
			{
				const FCornerPoint& Point = Curve[Index];
				const FVector2f Toward = Point.OnReach * Reach + Point.OnRadius * Radius + Point.OnGrowth * Growth;
				FVector2f Offset;
				switch (Corner)
				{
				case 0: Offset = FVector2f(-Toward.X, -Toward.Y); break; // starts pointing left
				case 1: Offset = FVector2f(Toward.Y, -Toward.X); break;  // starts pointing up
				case 2: Offset = FVector2f(Toward.X, Toward.Y); break;   // starts pointing right
				default: Offset = FVector2f(-Toward.Y, Toward.X); break; // starts pointing down
				}
				OutContour.Points.Add(Centers[Corner] + Offset);

				// The first point always belongs to the side the arc leaves and the last to the side it arrives at. On a
				// sharp corner those two points coincide, which is what gives per-side colours and widths a hard mitre
				// there instead of a blend along the whole edge.
				const bool bFirstHalf = Index * 2 < CornerSegments;
				OutContour.Sides.Add(bFirstHalf ? SideBefore[Corner] : SideAfter[Corner]);
			}

			if (Subdivision && Subdivision->Params[Corner].Num() > 0)
			{
				FVector2f EdgeStart, EdgeEnd;
				GetStraightEdge(Rect, Corner, EdgeStart, EdgeEnd);
				for (const float Param : Subdivision->Params[Corner])
				{
					OutContour.Points.Add(FMath::Lerp(EdgeStart, EdgeEnd, Param));
					OutContour.Sides.Add(SideAfter[Corner]);
				}
			}
		}
	}

	int32 ComputeCornerSegments(float RadiusInPixels)
	{
		if (RadiusInPixels < 0.5f)
		{
			return 1;
		}
		const float MaxError = 0.1f;
		const float HalfAngle = FMath::Acos(FMath::Clamp(1.f - MaxError / RadiusInPixels, -1.f, 1.f));
		return FMath::Clamp(FMath::CeilToInt32((UE_PI * 0.25f) / FMath::Max(HalfAngle, 0.01f)), 2, 32);
	}

	void ClipPolygon(const FPolygon& In, FVector2f Normal, float Distance, FPolygon& Out)
	{
		Out.Reset();
		const int32 Num = In.Num();
		if (Num < 3)
		{
			return;
		}

		FVector2f Previous = In[Num - 1];
		float PreviousSide = FVector2f::DotProduct(Previous, Normal) - Distance;
		for (int32 Index = 0; Index < Num; ++Index)
		{
			const FVector2f Current = In[Index];
			const float CurrentSide = FVector2f::DotProduct(Current, Normal) - Distance;
			if ((CurrentSide >= 0.f) != (PreviousSide >= 0.f))
			{
				const float Alpha = PreviousSide / (PreviousSide - CurrentSide);
				Out.Add(FMath::Lerp(Previous, Current, Alpha));
			}
			if (CurrentSide >= 0.f)
			{
				Out.Add(Current);
			}
			Previous = Current;
			PreviousSide = CurrentSide;
		}
		if (Out.Num() < 3)
		{
			Out.Reset();
		}
	}

	float Erf(float X)
	{
		// Abramowitz and Stegun 7.1.26: absolute error below 1.5e-7, far finer than an 8-bit alpha channel.
		const float Sign = X < 0.f ? -1.f : 1.f;
		X = FMath::Abs(X);
		const float T = 1.f / (1.f + 0.3275911f * X);
		const float Poly = ((((1.061405429f * T - 1.453152027f) * T + 1.421413741f) * T - 0.284496736f) * T + 0.254829592f) * T;
		return Sign * (1.f - Poly * FMath::Exp(-X * X));
	}

	FBlurredRect::FBlurredRect(const FRoundedRect& InRect, float InSigma)
		: Rect(InRect)
		, Sigma(FMath::Max(InSigma, UE_KINDA_SMALL_NUMBER))
		, Peak(1.f)
		, bStraight(InRect.Style.bCut || !InRect.HasRoundedCorners())
	{
		if (!bStraight)
		{
			// The distance-based profile below is exact for a straight edge. For a shape smaller than the blur it would
			// be too dark, so it is scaled to give the exact value of a blurred box at the centre.
			const FVector2f Size = Rect.GetSize();
			const float Scale = 1.f / (2.f * UE_SQRT_2 * Sigma);
			const float CenterCoverage = Erf(Size.X * Scale) * Erf(Size.Y * Scale);
			const float ProfileAtCenter = GaussianCdf(FMath::Min(Size.X, Size.Y) * 0.5f / Sigma);
			Peak = ProfileAtCenter > UE_SMALL_NUMBER ? CenterCoverage / ProfileAtCenter : 0.f;
		}
	}

	float FBlurredRect::Coverage(FVector2f Point) const
	{
		if (bStraight)
		{
			const float Scale = UE_INV_SQRT_2 / Sigma;
			const float CoverageX = 0.5f * (Erf((Point.X - Rect.Min.X) * Scale) - Erf((Point.X - Rect.Max.X) * Scale));
			const float CoverageY = 0.5f * (Erf((Point.Y - Rect.Min.Y) * Scale) - Erf((Point.Y - Rect.Max.Y) * Scale));
			float Coverage = CoverageX * CoverageY;
			if (Rect.Style.bCut)
			{
				const FVector2f FromMin = Point - Rect.Min;
				const FVector2f FromMax = Rect.Max - Point;
				const FVector2f FromCorner[4] = { FromMin, FVector2f(FromMax.X, FromMin.Y), FromMax, FVector2f(FromMin.X, FromMax.Y) };
				for (int32 Corner = 0; Corner < 4; ++Corner)
				{
					Coverage -= BlurredCutCoverage(FromCorner[Corner], Rect.Radii[Corner], Sigma);
				}
			}
			return FMath::Max(Coverage, 0.f);
		}
		return Peak * GaussianCdf(-Rect.SignedDistance(Point) / Sigma);
	}
}
