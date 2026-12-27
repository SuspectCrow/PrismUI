#include "Layout/PrismSidesRow.h"

#include "Layout/PrismNumberBox.h"
#include "Layout/PrismRowParts.h"
#include "Layout/PrismSides.h"
#include "Layout/SPrismDragHandle.h"
#include "PrismEditorStyle.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"
#include "Tokens/PrismDragEdit.h"
#include "Tokens/PrismTokenParts.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "PrismSidesRow"

namespace PrismSidesRowPrivate
{
	constexpr float IconSize = 14.f;
	constexpr float Gap = 5.f;
	constexpr float LineGap = 3.f;

	/** One control: which sides it edits and how it is marked. */
	struct FPart
	{
		uint8 Mask = PrismSideMask::All;
		FText Name;
		/** None for no icon. */
		FName Icon;
		/** Clockwise. */
		float Degrees = 0.f;
		/** The icon stands before the control, not in its box, so that boxes and chips below each other line up. */
		bool bIconOutside = false;
		/** A chip has no room inside: the icon stands before it, where another chip beside it has to be told apart. */
		bool bIconByChip = false;
		/** When its own empty diamond is there. Without it, whenever there is no one token. */
		TFunction<bool()> ShowsBind;
	};

	TSharedRef<SWidget> MakeIcon(const FPart& Part)
	{
		return SNew(SImage)
			.Image(PrismEditorStyle::GetBrush(Part.Icon))
			.DesiredSizeOverride(FVector2D(IconSize))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.RenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Part.Degrees))))
			.RenderTransformPivot(FVector2D(0.5, 0.5))
			.ToolTipText(Part.Name);
	}

	/** True when the sides follow one token, which a chip can show. */
	bool HasOneToken(const FPrismSides& Sides, uint8 Mask)
	{
		const TOptional<FName> Token = Sides.GetToken(Mask);
		return Token.IsSet() && !Token->IsNone();
	}

	FPrismNumberBoxArgs MakeNumberArgs(const TSharedRef<FPrismSides>& Sides, const FPart& Part, TOptional<float> Min)
	{
		FPrismNumberBoxArgs Args;
		Args.Tooltip = Part.Name;
		Args.Min = Min;
		Args.Hint = LOCTEXT("Mixed", "Mixed");
		Args.Value = TAttribute<TOptional<float>>::CreateLambda([Sides, Mask = Part.Mask]() { return Sides->GetShownNumber(Mask); });
		const TSharedRef<FPrismDragEdit> Edit = MakeShared<FPrismDragEdit>(Sides->GetValueHandles(Part.Mask), Part.Name);
		Args.Begin = [Edit]() { Edit->Begin(); };
		Args.End = [Edit]() { Edit->End(); };
		Args.Set = [Sides, Edit, Mask = Part.Mask](float Number)
		{
			// One undo step for the tokens it replaces and the number.
			const FScopedTransaction Transaction(LOCTEXT("SetNumber", "Edit Sides"));
			Sides->ReleaseForNumber(Mask);
			Edit->Set(LexToString(Number));
		};
		return Args;
	}

	TSharedRef<SWidget> MakeNumber(const TSharedRef<FPrismSides>& Sides, const FPart& Part, TOptional<float> Min)
	{
		FPrismNumberBoxArgs Args = MakeNumberArgs(Sides, Part, Min);
		if (!Part.Icon.IsNone() && !Part.bIconOutside)
		{
			Args.Lead = MakeIcon(Part);
		}
		return PrismNumberBox::Make(MoveTemp(Args));
	}

	/** The icon before a control. It drags the number while there is one, not a token. */
	TSharedRef<SWidget> MakeOutsideIcon(const TSharedRef<FPrismSides>& Sides, const FPart& Part, TOptional<float> Min)
	{
		const TSharedRef<FPrismNumberBoxArgs> Args = MakeShared<FPrismNumberBoxArgs>(MakeNumberArgs(Sides, Part, Min));
		if (Sides->CanHaveToken(Part.Mask))
		{
			Args->Value = TAttribute<TOptional<float>>::CreateLambda([Sides, Mask = Part.Mask]()
			{
				return HasOneToken(*Sides, Mask) ? TOptional<float>() : Sides->GetShownNumber(Mask);
			});
		}
		return SNew(SPrismDragHandle, Args)[MakeIcon(Part)];
	}

	TSharedRef<SWidget> MakePart(const TSharedRef<FPrismSides>& Sides, FPart Part, TOptional<float> Min)
	{
		const TSharedRef<SHorizontalBox> Box = SNew(SHorizontalBox);
		if (Part.bIconOutside)
		{
			Box->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[MakeOutsideIcon(Sides, Part, Min)];
		}
		const TSharedRef<SWidget> Number = MakeNumber(Sides, Part, Min);
		if (!Sides->CanHaveToken(Part.Mask))
		{
			Box->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[Number];
			return Box;
		}

		const TSharedRef<FPrismTokenField> Field = Sides->MakeTokenField(Part.Mask);
		TSharedRef<SWidget> Chip = PrismTokenParts::MakeChip(Field);
		if (Part.bIconByChip)
		{
			Chip = SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[MakeIcon(Part)]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Chip];
		}
		Box->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(SWidgetSwitcher)
			.WidgetIndex_Lambda([Sides, Mask = Part.Mask]() { return HasOneToken(*Sides, Mask) ? 1 : 0; })
			+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[Number]
			+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[Chip]
		];
		Box->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			PrismTokenParts::MakeBindButton(Field, [Sides, Mask = Part.Mask, Shows = Part.ShowsBind]()
			{
				return !HasOneToken(*Sides, Mask) && (!Shows || Shows());
			})
		];
		return Box;
	}

	/** Two controls side by side, each half of the line. */
	TSharedRef<SWidget> MakePair(const TSharedRef<SWidget>& First, const TSharedRef<SWidget>& Second)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(0.f, 0.f, Gap, 0.f)[First]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Second];
	}

	/** Radii below 0 mean nothing; a padding below 0 reaches out. */
	TOptional<float> GetMin(EPrismSidesLook Look)
	{
		return Look == EPrismSidesLook::Corners ? 0.f : TOptional<float>();
	}

	TSharedRef<SWidget> MakeClosedSides(const TSharedRef<FPrismSides>& Sides)
	{
		using namespace PrismSideMask;
		// While neither pair has a token, one diamond stands for both.
		const auto HasAny = [Sides]()
		{
			const TOptional<FName> Token = Sides->GetToken(All);
			return !Token.IsSet() || !Token->IsNone();
		};
		FPart Across;
		Across.Mask = Horizontal;
		Across.Name = LOCTEXT("Horizontal", "Left and right");
		Across.Icon = PrismEditorStyle::Sides;
		Across.bIconByChip = true;
		Across.ShowsBind = HasAny;
		FPart Down;
		Down.Mask = Vertical;
		Down.Name = LOCTEXT("Vertical", "Top and bottom");
		Down.Icon = PrismEditorStyle::Sides;
		Down.Degrees = 90.f;
		Down.bIconByChip = true;
		Down.ShowsBind = HasAny;

		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			MakePair(MakePart(Sides, MoveTemp(Across), {}), MakePart(Sides, MoveTemp(Down), {}))
		];
		if (Sides->CanHaveToken(All))
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
			[
				PrismTokenParts::MakeBindButton(Sides->MakeTokenField(All), [HasAny]() { return !HasAny(); })
			];
		}
		return Row;
	}
}

TSharedRef<SWidget> PrismSidesRow::MakeHeader(const TSharedRef<FPrismSides>& Sides, EPrismSidesLook Look, TFunction<bool()> IsOpen, TFunction<void()> Toggle)
{
	using namespace PrismSidesRowPrivate;
	const bool bCorners = Look == EPrismSidesLook::Corners;
	FPart Whole;
	Whole.Name = bCorners ? LOCTEXT("AllCorners", "All four corners") : LOCTEXT("AllSides", "All four sides");
	Whole.Icon = bCorners ? PrismEditorStyle::Corner : FName();
	TSharedRef<SWidget> Main = MakePart(Sides, MoveTemp(Whole), GetMin(Look));
	if (!bCorners)
	{
		Main = SNew(SWidgetSwitcher)
			.WidgetIndex_Lambda([IsOpen]() { return IsOpen() ? 1 : 0; })
			+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[MakeClosedSides(Sides)]
			+ SWidgetSwitcher::Slot().VAlign(VAlign_Center)[Main];
	}

	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.IsEnabled_Lambda([Sides]() { return Sides->CanEdit(); })
			[
				Main
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(Gap, 0.f, 0.f, 0.f)
		[
			PrismRowParts::MakeIconButton(PrismEditorStyle::GetBrush(PrismEditorStyle::Each),
				bCorners ? LOCTEXT("EachCorner", "Each corner on its own") : LOCTEXT("EachSide", "Each side on its own"), MoveTemp(Toggle), IsOpen)
		];
}

TSharedRef<SWidget> PrismSidesRow::MakeOne(const TSharedRef<FPrismSides>& Sides, uint8 Mask, const FText& Name, TOptional<float> Min)
{
	using namespace PrismSidesRowPrivate;
	FPart Part;
	Part.Mask = Mask;
	Part.Name = Name;
	return MakePart(Sides, MoveTemp(Part), Min);
}

TSharedRef<SWidget> PrismSidesRow::MakeFour(const TSharedRef<FPrismSides>& Sides, EPrismSidesLook Look, TOptional<float> Min)
{
	using namespace PrismSidesRowPrivate;
	const bool bCorners = Look == EPrismSidesLook::Corners;
	const auto Make = [&Sides, Look, bCorners, Min](int32 Index, const FText& Name, float Degrees)
	{
		FPart Part;
		Part.Mask = PrismSideMask::Of(Index);
		Part.Name = Name;
		Part.Icon = bCorners ? PrismEditorStyle::Corner : PrismEditorStyle::Side;
		Part.Degrees = Degrees;
		Part.bIconOutside = true;
		return MakePart(Sides, MoveTemp(Part), Min.IsSet() ? Min : GetMin(Look));
	};
	// Sides are stored left, top, right, bottom; corners clockwise from the top left. The icons turn the same way.
	const TSharedRef<SWidget> First = bCorners
		? MakePair(Make(0, LOCTEXT("TopLeft", "Top left"), 0.f), Make(1, LOCTEXT("TopRight", "Top right"), 90.f))
		: MakePair(Make(0, LOCTEXT("Left", "Left"), 0.f), Make(2, LOCTEXT("Right", "Right"), 180.f));
	const TSharedRef<SWidget> Second = bCorners
		? MakePair(Make(3, LOCTEXT("BottomLeft", "Bottom left"), 270.f), Make(2, LOCTEXT("BottomRight", "Bottom right"), 180.f))
		: MakePair(Make(1, LOCTEXT("Top", "Top"), 90.f), Make(3, LOCTEXT("Bottom", "Bottom"), 270.f));
	return SNew(SVerticalBox)
		.IsEnabled_Lambda([Sides]() { return Sides->CanEdit(); })
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, LineGap, 0.f, 0.f)[First]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, LineGap)[Second];
}

#undef LOCTEXT_NAMESPACE
