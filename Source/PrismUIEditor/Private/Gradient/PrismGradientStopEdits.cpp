#include "Gradient/PrismGradientStopEdits.h"

#include "Algo/Reverse.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/OutputDeviceNull.h"

namespace PrismGradientStopEditsPrivate
{
	/** The first line of copied stops: text without it is not ours. */
	const TCHAR* const Header = TEXT("PrismGradientStops");
	/** Closer than this, two stops sit at one place: a copy there would hide behind its original. */
	constexpr float SamePlace = 1e-3f;
}

FFloatInterval PrismGradientStopEdits::GetShownRange(TConstArrayView<FPrismGradientStop> Stops)
{
	FFloatInterval Range(0.f, 1.f);
	for (const FPrismGradientStop& Stop : Stops)
	{
		Range.Include(Stop.Position);
	}
	return Range;
}

bool PrismGradientStopEdits::Duplicate(TArray<FPrismGradientStop>& Stops, int32 Index)
{
	using namespace PrismGradientStopEditsPrivate;
	if (!Stops.IsValidIndex(Index))
	{
		return false;
	}
	// The ends of the gradient count as neighbours of a stop between them, and of a lone one.
	const float Position = Stops[Index].Position;
	const bool bEnds = Stops.Num() == 1 || (Position >= 0.f && Position <= 1.f);
	float Next = bEnds && Position < 1.f ? 1.f : UE_BIG_NUMBER;
	float Previous = bEnds && Position > 0.f ? 0.f : -UE_BIG_NUMBER;
	for (int32 Other = 0; Other < Stops.Num(); ++Other)
	{
		const float OtherPosition = Stops[Other].Position;
		if (Other == Index)
		{
			continue;
		}
		if (OtherPosition > Position + SamePlace)
		{
			Next = FMath::Min(Next, OtherPosition);
		}
		else if (OtherPosition < Position - SamePlace)
		{
			Previous = FMath::Max(Previous, OtherPosition);
		}
	}
	FPrismGradientStop Copy = Stops[Index];
	Copy.Position = Next < UE_BIG_NUMBER && Next > Position + SamePlace ? (Position + Next) * 0.5f : (Previous + Position) * 0.5f;
	Stops.Insert(Copy, Index + 1);
	return true;
}

namespace PrismGradientStopEditsPrivate
{
	/** Valid indices, highest first, without repeats: removing or inserting there leaves the lower ones in place. */
	TArray<int32> HighestFirst(const TArray<FPrismGradientStop>& Stops, TConstArrayView<int32> Indices)
	{
		TArray<int32> Sorted;
		for (const int32 Index : Indices)
		{
			if (Stops.IsValidIndex(Index))
			{
				Sorted.AddUnique(Index);
			}
		}
		Sorted.Sort(TGreater<int32>());
		return Sorted;
	}
}

bool PrismGradientStopEdits::DuplicateEach(TArray<FPrismGradientStop>& Stops, TConstArrayView<int32> Indices)
{
	const TArray<int32> Sorted = PrismGradientStopEditsPrivate::HighestFirst(Stops, Indices);
	for (const int32 Index : Sorted)
	{
		Duplicate(Stops, Index);
	}
	return !Sorted.IsEmpty();
}

bool PrismGradientStopEdits::RemoveEach(TArray<FPrismGradientStop>& Stops, TConstArrayView<int32> Indices)
{
	const TArray<int32> Sorted = PrismGradientStopEditsPrivate::HighestFirst(Stops, Indices);
	if (Sorted.IsEmpty() || Sorted.Num() >= Stops.Num())
	{
		return false;
	}
	for (const int32 Index : Sorted)
	{
		Stops.RemoveAt(Index);
	}
	return true;
}

void PrismGradientStopEdits::Reverse(TArray<FPrismGradientStop>& Stops)
{
	// The list too: two stops at one position, a hard edge, change sides.
	Algo::Reverse(Stops);
	for (FPrismGradientStop& Stop : Stops)
	{
		Stop.Position = 1.f - Stop.Position;
	}
}

TArray<int32> PrismGradientStopEdits::Sort(TArray<FPrismGradientStop>& Stops)
{
	TArray<int32> Order;
	Order.Reserve(Stops.Num());
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		Order.Add(Index);
	}
	Order.StableSort([&Stops](int32 A, int32 B) { return Stops[A].Position < Stops[B].Position; });

	TArray<FPrismGradientStop> Sorted;
	Sorted.Reserve(Stops.Num());
	TArray<int32> NewIndices;
	NewIndices.SetNumUninitialized(Stops.Num());
	for (const int32 Old : Order)
	{
		NewIndices[Old] = Sorted.Add(Stops[Old]);
	}
	Stops = MoveTemp(Sorted);
	return NewIndices;
}

void PrismGradientStopEdits::FSelection::Click(int32 Index, bool bShift, bool bControl)
{
	if (bShift && Anchor != INDEX_NONE)
	{
		Indices.Reset();
		for (int32 Row = FMath::Min(Anchor, Index); Row <= FMath::Max(Anchor, Index); ++Row)
		{
			Indices.Add(Row);
		}
		return;
	}
	if (bControl)
	{
		if (Indices.Remove(Index) == 0)
		{
			Indices.Add(Index);
			Indices.Sort();
		}
	}
	else
	{
		Indices = { Index };
	}
	Anchor = Index;
}

void PrismGradientStopEdits::FSelection::Clear()
{
	Indices.Reset();
	Anchor = INDEX_NONE;
}

FString PrismGradientStopEdits::ToText(TConstArrayView<FPrismGradientStop> Stops)
{
	FString Text = PrismGradientStopEditsPrivate::Header;
	for (const FPrismGradientStop& Stop : Stops)
	{
		FString Line;
		FPrismGradientStop::StaticStruct()->ExportText(Line, &Stop, nullptr, nullptr, PPF_None, nullptr);
		Text += LINE_TERMINATOR;
		Text += Line;
	}
	return Text;
}

bool PrismGradientStopEdits::FromText(const FString& Text, TArray<FPrismGradientStop>& OutStops)
{
	OutStops.Reset();
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines);
	if (Lines.Num() < 2 || Lines[0].TrimStartAndEnd() != PrismGradientStopEditsPrivate::Header)
	{
		return false;
	}
	for (int32 Line = 1; Line < Lines.Num(); ++Line)
	{
		const FString Trimmed = Lines[Line].TrimStartAndEnd();
		FPrismGradientStop Stop;
		FOutputDeviceNull Errors;
		const TCHAR* End = FPrismGradientStop::StaticStruct()->ImportText(*Trimmed, &Stop, nullptr, PPF_None, &Errors,
			FPrismGradientStop::StaticStruct()->GetName());
		if (!End || End == *Trimmed)
		{
			OutStops.Reset();
			return false;
		}
		OutStops.Add(Stop);
	}
	return true;
}

void PrismGradientStopEdits::CopyToClipboard(TConstArrayView<FPrismGradientStop> Stops)
{
	FPlatformApplicationMisc::ClipboardCopy(*ToText(Stops));
}

bool PrismGradientStopEdits::ReadClipboard(TArray<FPrismGradientStop>& OutStops)
{
	FString Text;
	FPlatformApplicationMisc::ClipboardPaste(Text);
	return FromText(Text, OutStops);
}
