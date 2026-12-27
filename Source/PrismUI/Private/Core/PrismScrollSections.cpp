#include "Core/PrismScrollSections.h"

float PrismScrollSections::GetReadingLine(TConstArrayView<FPrismSectionSpan> Sections, const FPrismScrollView& View, float LineOffset)
{
	const float Top = View.Offset + LineOffset;
	if (View.MaxOffset <= Tolerance)
	{
		return Top + Tolerance;
	}

	// The furthest offset that puts a section's start on the line, at the end at the latest. Past it, the sections left
	// can never reach the line, so the line walks down the view to the end of the content and passes each of them on
	// the way. When the last section reaches the line (End Space For Sections), there is no such walk.
	float RampStart = 0.f;
	for (const FPrismSectionSpan& Section : Sections)
	{
		const float Target = Section.Start - LineOffset;
		if (Section.bMeasured && Target <= View.MaxOffset + Tolerance)
		{
			RampStart = FMath::Max(RampStart, Target);
		}
	}
	if (View.Offset <= RampStart || RampStart >= View.MaxOffset - Tolerance)
	{
		return Top + Tolerance;
	}
	const float Progress = FMath::Clamp((View.Offset - RampStart) / (View.MaxOffset - RampStart), 0.f, 1.f);
	return FMath::Min(FMath::Lerp(Top, View.ContentLength, Progress) + Tolerance, View.ContentLength - Tolerance);
}

int32 PrismScrollSections::FindAt(TConstArrayView<FPrismSectionSpan> Sections, float Position)
{
	// Parents come first, so the last one that holds the position is the deepest.
	return Sections.FindLastByPredicate([Position](const FPrismSectionSpan& Section)
	{
		return Section.bMeasured && Position >= Section.Start && Position < Section.End;
	});
}

int32 PrismScrollSections::FindActive(TConstArrayView<FPrismSectionSpan> Sections, const FPrismScrollView& View, float LineOffset)
{
	const float Line = GetReadingLine(Sections, View, LineOffset);

	// The last start the line has passed. Sections come in tree order, parents first, so of a parent and a child that
	// start at the same place the child wins.
	int32 First = INDEX_NONE;
	int32 LastStarted = INDEX_NONE;
	for (int32 Index = 0; Index < Sections.Num(); ++Index)
	{
		const FPrismSectionSpan& Section = Sections[Index];
		if (!Section.bMeasured)
		{
			continue;
		}
		if (First == INDEX_NONE)
		{
			First = Index;
		}
		if (Section.Start <= Line && (LastStarted == INDEX_NONE || Section.Start >= Sections[LastStarted].Start))
		{
			LastStarted = Index;
		}
	}

	if (LastStarted != INDEX_NONE)
	{
		return LastStarted;
	}
	return First;
}

float PrismScrollSections::GetTargetOffset(const FPrismSectionSpan& Section, const FPrismScrollView& View, float LineOffset)
{
	return FMath::Clamp(Section.Start - LineOffset, 0.f, FMath::Max(View.MaxOffset, 0.f));
}

int32 PrismScrollSections::GetDepth(TConstArrayView<FPrismSectionSpan> Sections, int32 Index)
{
	int32 Depth = 0;
	// Parents come before their children, so the walk always ends; the bound guards a broken list.
	for (int32 Parent = Sections.IsValidIndex(Index) ? Sections[Index].Parent : INDEX_NONE; Sections.IsValidIndex(Parent) && Parent < Index; Parent = Sections[Parent].Parent)
	{
		Index = Parent;
		++Depth;
	}
	return Depth;
}

int32 PrismScrollSections::GetTopLevel(TConstArrayView<FPrismSectionSpan> Sections, int32 Index)
{
	if (!Sections.IsValidIndex(Index))
	{
		return INDEX_NONE;
	}
	while (Sections.IsValidIndex(Sections[Index].Parent) && Sections[Index].Parent < Index)
	{
		Index = Sections[Index].Parent;
	}
	return Index;
}

int32 PrismScrollSections::GetTopLevelNumber(TConstArrayView<FPrismSectionSpan> Sections, int32 Index)
{
	const int32 TopLevel = GetTopLevel(Sections, Index);
	if (TopLevel == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	int32 Number = 0;
	for (int32 Each = 0; Each < TopLevel; ++Each)
	{
		Number += Sections[Each].Parent == INDEX_NONE ? 1 : 0;
	}
	return Number;
}

int32 PrismScrollSections::FindTopLevelByNumber(TConstArrayView<FPrismSectionSpan> Sections, int32 Number)
{
	for (int32 Index = 0; Index < Sections.Num() && Number >= 0; ++Index)
	{
		if (Sections[Index].Parent == INDEX_NONE && Number-- == 0)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}
