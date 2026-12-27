#include "Core/PrismSideTokens.h"

#include "Core/PrismTheme.h"

FMargin FPrismSideTokens::Resolve(const UPrismTheme* Theme, const FMargin& Values) const
{
	FMargin Result = Values;
	if (Theme)
	{
		// FindNumber leaves the number alone when it finds nothing.
		Theme->FindNumber(Left, Result.Left);
		Theme->FindNumber(Top, Result.Top);
		Theme->FindNumber(Right, Result.Right);
		Theme->FindNumber(Bottom, Result.Bottom);
	}
	return Result;
}
