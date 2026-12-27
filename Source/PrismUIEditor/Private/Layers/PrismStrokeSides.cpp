#include "Layers/PrismStrokeSides.h"

#include "Layout/PrismStructEdit.h"

#define LOCTEXT_NAMESPACE "PrismStrokeSides"

namespace PrismStrokeSidesPrivate
{
	constexpr int32 NumSides = 4;
	/** In the order of EPrismStrokeSides, after All. */
	float FMargin::* const Widths[NumSides] = { &FMargin::Left, &FMargin::Top, &FMargin::Right, &FMargin::Bottom };
	FName FPrismSideTokens::* const Tokens[NumSides] = { &FPrismSideTokens::Left, &FPrismSideTokens::Top, &FPrismSideTokens::Right, &FPrismSideTokens::Bottom };

	int32 ToIndex(EPrismStrokeSides Sides)
	{
		return static_cast<int32>(Sides) - 1;
	}
}

EPrismStrokeSides PrismStrokeSides::Get(const FPrismStroke& Stroke)
{
	using namespace PrismStrokeSidesPrivate;
	if (!Stroke.bPerSideWidth)
	{
		return EPrismStrokeSides::All;
	}
	EPrismStrokeSides Result = EPrismStrokeSides::Custom;
	for (int32 Index = 0; Index < NumSides; ++Index)
	{
		if (Stroke.SideWidths.*Widths[Index] != 0.f || !(Stroke.SideWidthTokens.*Tokens[Index]).IsNone())
		{
			if (Result != EPrismStrokeSides::Custom)
			{
				return EPrismStrokeSides::Custom;
			}
			Result = static_cast<EPrismStrokeSides>(Index + 1);
		}
	}
	return Result;
}

void PrismStrokeSides::Set(FPrismStroke& Stroke, EPrismStrokeSides Sides)
{
	using namespace PrismStrokeSidesPrivate;
	const EPrismStrokeSides Before = Get(Stroke);
	// From different widths there is none to take along: the one for all sides is still there.
	FPrismScalar Width = Stroke.Width;
	if (Before != EPrismStrokeSides::All && Before != EPrismStrokeSides::Custom)
	{
		Width.Value = Stroke.SideWidths.*Widths[ToIndex(Before)];
		Width.Token = Stroke.SideWidthTokens.*Tokens[ToIndex(Before)];
	}
	if (Sides == EPrismStrokeSides::All)
	{
		Stroke.bPerSideWidth = false;
		Stroke.Width = Width;
		return;
	}
	if (Sides == EPrismStrokeSides::Custom && Before != EPrismStrokeSides::All)
	{
		return;
	}
	Stroke.bPerSideWidth = true;
	for (int32 Index = 0; Index < NumSides; ++Index)
	{
		const bool bOn = Sides == EPrismStrokeSides::Custom || ToIndex(Sides) == Index;
		Stroke.SideWidths.*Widths[Index] = bOn ? Width.Value : 0.f;
		Stroke.SideWidthTokens.*Tokens[Index] = bOn ? Width.Token : FName();
	}
}

TOptional<EPrismStrokeSides> PrismStrokeSides::Read(const IPropertyHandle& Stroke)
{
	TOptional<EPrismStrokeSides> Result;
	for (const FPrismStroke* Value : PrismStructEdit::Read<FPrismStroke>(Stroke))
	{
		const EPrismStrokeSides Sides = Get(*Value);
		if (Result.IsSet() && *Result != Sides)
		{
			return {};
		}
		Result = Sides;
	}
	return Result;
}

void PrismStrokeSides::Write(const TSharedRef<IPropertyHandle>& Stroke, EPrismStrokeSides Sides)
{
	PrismStructEdit::Edit<FPrismStroke>(Stroke, LOCTEXT("SetSides", "Set Stroke Sides"), [Sides](FPrismStroke& Value, int32) { Set(Value, Sides); });
}

#undef LOCTEXT_NAMESPACE
