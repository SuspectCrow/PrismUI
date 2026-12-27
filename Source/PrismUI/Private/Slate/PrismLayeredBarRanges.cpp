#include "Slate/PrismLayeredBarRanges.h"

void PrismLayeredBarRanges::Compute(TConstArrayView<FPrismBarLayerRule> Rules, TConstArrayView<float> Values, TArray<FPrismBarRange, TInlineAllocator<8>>& OutRanges)
{
	const int32 Num = Rules.Num();
	OutRanges.Reset();
	OutRanges.SetNum(Num);

	const auto ValueOf = [&Values](int32 Index)
	{
		return Values.IsValidIndex(Index) ? FMath::Clamp(Values[Index], 0.f, 1.f) : 0.f;
	};
	const auto CanBeMeasuredFrom = [&Rules](int32 Index)
	{
		return Rules.IsValidIndex(Index) && (Rules[Index].Kind == EPrismBarLayerKind::Fill || Rules[Index].Kind == EPrismBarLayerKind::Attached);
	};

	// Caps first: they set the limit every other layer stops at.
	float Limit = 1.f;
	for (int32 Index = 0; Index < Num; ++Index)
	{
		if (Rules[Index].Kind == EPrismBarLayerKind::Cap)
		{
			const float From = FMath::Max(Limit - ValueOf(Index), 0.f);
			OutRanges[Index] = { From, Limit };
			Limit = From;
		}
	}

	// Fills, then Attached layers in list order, so a chain (bleed attached to poison attached to health) resolves.
	for (int32 Index = 0; Index < Num; ++Index)
	{
		if (Rules[Index].Kind == EPrismBarLayerKind::Fill)
		{
			OutRanges[Index] = { 0.f, FMath::Min(ValueOf(Index), Limit) };
		}
	}
	for (int32 Index = 0; Index < Num; ++Index)
	{
		const FPrismBarLayerRule& Rule = Rules[Index];
		if (Rule.Kind != EPrismBarLayerKind::Attached || !CanBeMeasuredFrom(Rule.Target) || Rule.Target >= Index)
		{
			continue;
		}
		const FPrismBarRange& Target = OutRanges[Rule.Target];
		if (Target.IsEmpty() && Rule.Side == EPrismBarAttachSide::Inward)
		{
			continue;
		}
		const float Length = ValueOf(Index);
		OutRanges[Index] = Rule.Side == EPrismBarAttachSide::Inward
			? FPrismBarRange{ FMath::Max(Target.To - Length, Target.From), Target.To }
			: FPrismBarRange{ Target.To, FMath::Min(Target.To + Length, Limit) };
	}

	for (int32 Index = 0; Index < Num; ++Index)
	{
		const FPrismBarLayerRule& Rule = Rules[Index];
		if (Rule.Kind == EPrismBarLayerKind::Trail && CanBeMeasuredFrom(Rule.Target))
		{
			OutRanges[Index] = { OutRanges[Rule.Target].To, FMath::Min(ValueOf(Index), Limit) };
		}
	}

	// One shape for "nothing here", so callers and tests need not care how an empty range came about.
	for (FPrismBarRange& Range : OutRanges)
	{
		if (Range.IsEmpty())
		{
			Range = FPrismBarRange();
		}
	}
}
