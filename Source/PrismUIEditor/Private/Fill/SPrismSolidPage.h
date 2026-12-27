#pragma once

#include "CoreMinimal.h"
#include "Fill/PrismHsv.h"
#include "Widgets/SCompoundWidget.h"

class FPrismDragEdit;
class FPrismFillEdit;
class SWrapBox;

/** A plain colour in the fill window: the colour area, the hue and the opacity, the hex, and the theme's colours to bind it to. */
class SPrismSolidPage : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismSolidPage) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismFillEdit>& InFill);
	/** Shows the theme's colours again when they changed. */
	void Refresh();

private:
	struct FThemeColor
	{
		FName Token;
		FLinearColor Color;

		bool operator==(const FThemeColor& Other) const = default;
	};

	/** The colour on screen as the area has it. */
	const FPrismHsv& GetHsv();
	void Pick(const FPrismHsv& Picked);
	TSharedRef<SWidget> MakeBars();
	TSharedRef<SWidget> MakeThemeColor(const FThemeColor& Entry);

	TSharedPtr<FPrismFillEdit> Fill;
	TSharedPtr<FPrismDragEdit> Opacity;
	FPrismHsv Hsv;
	TArray<FThemeColor> ThemeColors;
	TSharedPtr<SWrapBox> Swatches;
};
