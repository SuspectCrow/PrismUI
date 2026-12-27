#include "Gradient/PrismGradientLine.h"

#include "Gradient/PrismGradientEditSession.h"

namespace PrismGradientLinePrivate
{
	constexpr double RingShare = 0.35;
	constexpr double SnapDegrees = 15.0;
	constexpr double FullTurn = 360.0;
	/** An end this near the other would leave the line without a direction. */
	constexpr double MinLineLength = 1.0;
	constexpr double MinRadius = 0.01;
	/** Numbers a hand can set and read. */
	constexpr double AngleStep = 0.01;
	constexpr double ShareStep = 0.0001;

	FVector2D GetDirection(double Degrees)
	{
		const double Radians = FMath::DegreesToRadians(Degrees);
		return FVector2D(FMath::Sin(Radians), -FMath::Cos(Radians));
	}

	/** 0 is up, clockwise, 0 to 360. */
	double GetDegrees(const FVector2D& Direction, bool bSnap)
	{
		const double Degrees = FMath::GridSnap(FMath::RadiansToDegrees(FMath::Atan2(Direction.X, -Direction.Y)), bSnap ? SnapDegrees : AngleStep);
		const double Turned = FMath::Fmod(Degrees + FullTurn, FullTurn);
		return Turned;
	}

	double GetLength(const FVector2D& Size, const FVector2D& Direction)
	{
		return FMath::Max(FMath::Abs(Size.X * Direction.X) + FMath::Abs(Size.Y * Direction.Y), UE_KINDA_SMALL_NUMBER);
	}

	double GetLinearPosition(const FVector2D& Size, const FVector2D& Direction, const FVector2D& Point)
	{
		return FVector2D::DotProduct(Point - Size * 0.5, Direction) / GetLength(Size, Direction) + 0.5;
	}

	void DragEnd(FPrismGradientEdit& Gradient, bool bLast, const FVector2D& Size, const FVector2D& Point, bool bAngleOnly, bool bSnap, FVector2D& Anchor)
	{
		const FFloatInterval Ends = PrismGradientLine::GetEnds(Gradient.Stops);
		if (bAngleOnly)
		{
			// The positions cannot follow, so the line keeps its middle on the box's and its ends turn around it.
			Anchor = FVector2D(0.5, 0.5);
			const FVector2D Away = Point - Size * 0.5;
			if (Away.Size() >= MinLineLength)
			{
				const bool bAfterMiddle = (bLast ? Ends.Max : Ends.Min) > 0.5f || (bLast && Ends.Max == 0.5f);
				Gradient.Shape.Angle = static_cast<float>(GetDegrees(bAfterMiddle ? Away : -Away, bSnap));
			}
			return;
		}

		const FVector2D Fixed = PrismGradientLine::GetPoint(Gradient.Shape, Size, Anchor, bLast ? Ends.Min : Ends.Max);
		const FVector2D Away = bLast ? Point - Fixed : Fixed - Point;
		if (Away.Size() < MinLineLength)
		{
			return;
		}
		const double Degrees = GetDegrees(Away, bSnap);
		const FVector2D Direction = GetDirection(Degrees);
		const double NewLength = FMath::Max(FVector2D::DotProduct(Away, Direction), MinLineLength) / GetLength(Size, Direction);
		const double FixedPosition = GetLinearPosition(Size, Direction, Fixed);
		const double NewMin = bLast ? FixedPosition : FixedPosition - NewLength;
		for (FPrismGradientStop& Stop : Gradient.Stops)
		{
			const double Share = (Stop.Position - Ends.Min) / Ends.Size();
			Stop.Position = static_cast<float>(FMath::GridSnap(NewMin + Share * NewLength, ShareStep));
		}
		Gradient.Shape.Angle = static_cast<float>(Degrees);
		Anchor = Fixed / Size;
	}
}

FVector2D FPrismGradientBox::FromSurface(const FVector2D& Point) const
{
	const double Determinant = FVector2D::CrossProduct(AxisX, AxisY);
	const FVector2D Delta = Point - Origin;
	return FMath::IsNearlyZero(Determinant) ? FVector2D::ZeroVector
		: FVector2D(FVector2D::CrossProduct(Delta, AxisY), FVector2D::CrossProduct(AxisX, Delta)) / Determinant;
}

bool FPrismGradientBox::IsValid() const
{
	return Size.X > 0.0 && Size.Y > 0.0 && !FMath::IsNearlyZero(FVector2D::CrossProduct(AxisX, AxisY));
}

double PrismGradientLine::GetRingRadius(const FVector2D& Size)
{
	return Size.GetMin() * PrismGradientLinePrivate::RingShare;
}

FVector2D PrismGradientLine::GetPoint(const FPrismGradientShape& Shape, const FVector2D& Size, const FVector2D& Anchor, float Position)
{
	using namespace PrismGradientLinePrivate;
	const FVector2D Center = Shape.Center * Size;
	switch (Shape.Type)
	{
	case EPrismGradientType::Radial:
		return Center + FVector2D(Shape.Radius.X * Size.X * Position, 0.0);
	case EPrismGradientType::Angular:
		return Center + GetDirection(Shape.Angle + Position * FullTurn) * GetRingRadius(Size);
	default:
		break;
	}
	const FVector2D Direction = GetDirection(Shape.Angle);
	const FVector2D Through = Anchor * Size;
	return Through + Direction * ((Position - GetLinearPosition(Size, Direction, Through)) * GetLength(Size, Direction));
}

float PrismGradientLine::GetPosition(const FPrismGradientShape& Shape, const FVector2D& Size, const FVector2D& Point, float Previous)
{
	using namespace PrismGradientLinePrivate;
	double Position = 0.0;
	switch (Shape.Type)
	{
	case EPrismGradientType::Radial:
		// Nothing is drawn before the centre.
		Position = FMath::Max((Point.X - Shape.Center.X * Size.X) / FMath::Max(Shape.Radius.X * Size.X, UE_KINDA_SMALL_NUMBER), 0.0);
		break;
	case EPrismGradientType::Angular:
	{
		const FVector2D Away = Point - Shape.Center * Size;
		const double Turns = FMath::Atan2(Away.X, -Away.Y) / UE_DOUBLE_TWO_PI - Shape.Angle / FullTurn;
		Position = FMath::Clamp(Turns + FMath::RoundToDouble(Previous - Turns), 0.0, 1.0);
		break;
	}
	default:
		Position = GetLinearPosition(Size, GetDirection(Shape.Angle), Point);
		break;
	}
	return static_cast<float>(FMath::GridSnap(Position, ShareStep));
}

FFloatInterval PrismGradientLine::GetEnds(TConstArrayView<FPrismGradientStop> Stops)
{
	FFloatInterval Ends;
	for (const FPrismGradientStop& Stop : Stops)
	{
		Ends.Include(Stop.Position);
	}
	return Ends.IsValid() && Ends.Size() > UE_KINDA_SMALL_NUMBER ? Ends : FFloatInterval(0.f, 1.f);
}

FPrismGradientEdit PrismGradientLine::DragHandle(const FPrismGradientEdit& Before, EPrismGradientPart Handle, const FVector2D& Size, const FVector2D& Point,
	bool bAngleOnly, bool bSnap, FVector2D& Anchor)
{
	using namespace PrismGradientLinePrivate;
	FPrismGradientEdit After = Before;
	FPrismGradientShape& Shape = After.Shape;
	const FVector2D Away = Point - Shape.Center * Size;
	const auto GetRadius = [](double Distance, double Side) { return FMath::Max(FMath::GridSnap(FMath::Abs(Distance) / Side, ShareStep), MinRadius); };
	switch (Handle)
	{
	case EPrismGradientPart::Start:
	case EPrismGradientPart::End:
		DragEnd(After, Handle == EPrismGradientPart::End, Size, Point, bAngleOnly, bSnap, Anchor);
		break;
	case EPrismGradientPart::Center:
		Shape.Center = FVector2D(FMath::GridSnap(Point.X / Size.X, ShareStep), FMath::GridSnap(Point.Y / Size.Y, ShareStep));
		break;
	case EPrismGradientPart::RadiusX:
		Shape.Radius.X = GetRadius(Away.X, Size.X);
		break;
	case EPrismGradientPart::RadiusY:
		Shape.Radius.Y = GetRadius(Away.Y, Size.Y);
		break;
	case EPrismGradientPart::Angle:
		if (Away.Size() >= MinLineLength)
		{
			Shape.Angle = static_cast<float>(GetDegrees(Away, bSnap));
		}
		break;
	default:
		break;
	}
	return After;
}
