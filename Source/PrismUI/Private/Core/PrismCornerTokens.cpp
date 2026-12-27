#include "Core/PrismCornerTokens.h"

#include "Core/PrismTheme.h"

FPrismCornerTokens FPrismCornerTokens::GetTurned() const
{
	FPrismCornerTokens Result;
	Result.TopRight = TopLeft;
	Result.BottomRight = TopRight;
	Result.BottomLeft = BottomRight;
	Result.TopLeft = BottomLeft;
	return Result;
}

FVector4f FPrismCornerTokens::Resolve(const UPrismTheme* Theme, const FVector4f& Radii) const
{
	FVector4f Result = Radii;
	if (Theme)
	{
		// FindNumber leaves the number alone when it finds nothing.
		Theme->FindNumber(TopLeft, Result.X);
		Theme->FindNumber(TopRight, Result.Y);
		Theme->FindNumber(BottomRight, Result.Z);
		Theme->FindNumber(BottomLeft, Result.W);
	}
	return Result;
}
