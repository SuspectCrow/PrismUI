#pragma once

#include "CoreMinimal.h"
#include "Misc/Attribute.h"
#include "Widgets/SCompoundWidget.h"

class IDetailChildrenBuilder;
class IDetailPropertyRow;
class IPropertyHandle;
struct FPrismNumberBoxArgs;

/**
 * Makes its content the first time it is laid out. The panel builds every row up front, also those of a closed layer or of
 * a state whose tab is not open, and most are never seen.
 */
class SPrismLazy : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismLazy) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TFunction<TSharedRef<SWidget>()> InMake);

protected:
	virtual bool CustomPrepass(float LayoutScaleMultiplier) override;

private:
	TFunction<TSharedRef<SWidget>()> Make;
};

struct FPrismSliderArgs
{
	float Min = 0.f;
	/** The end of the slider. The box beside it takes a larger number. */
	float Max = 1.f;
	/** 0 to 1 shown as 0% to 100%. */
	bool bPercent = false;
	/** What a drag of the slider rounds to; a percentage goes by whole ones. */
	float Step = 1.f;
	/** A value with a name, written below the track. */
	TOptional<float> Mark;
	FText MarkName;
};

/** Small controls the rows of layers, states and layouts share. */
namespace PrismRowParts
{
	/** A button with only an icon. Lit, when given, says when it is on. */
	TSharedRef<SWidget> MakeIconButton(TAttribute<const FSlateBrush*> Icon, const FText& Tooltip, TFunction<void()> OnClick, TFunction<bool()> IsLit = nullptr);

	/** A bin, fainter than the buttons beside it. */
	TSharedRef<SWidget> MakeDeleteButton(const FText& Tooltip, TFunction<void()> OnClick);

	/** Buttons side by side, one of them on. Get is unset while the selected objects differ. */
	TSharedRef<SWidget> MakeSegments(const TArray<FText>& Names, TFunction<TOptional<int32>()> Get, TFunction<void(int32)> Set);
	/** For an enum property: a name for each value, in their order. */
	TSharedRef<SWidget> MakeEnumSegments(const TSharedRef<IPropertyHandle>& Enum, const TArray<FText>& Names);

	/** The box of a float property. */
	TSharedRef<SWidget> MakeNumber(const TSharedRef<IPropertyHandle>& Number, TOptional<float> Min, TSharedPtr<SWidget> Lead = nullptr);

	/** A slider and the number's box. */
	TSharedRef<SWidget> MakeSlider(const TSharedRef<IPropertyHandle>& Number, const FPrismSliderArgs& Args);

	/** The same for a number that is no property. Lead and Trail stay in the box. */
	TSharedRef<SWidget> MakeSlider(FPrismNumberBoxArgs&& Number, const FPrismSliderArgs& Args);

	/** The heading of a part of a look. */
	TSharedRef<SWidget> MakeTitle(const FText& Title);

	/** The property's own row, with its reset arrow and copy and paste, and this control for its value. Name: when it is not the property's. */
	IDetailPropertyRow& AddRow(IDetailChildrenBuilder& Builder, const TSharedRef<IPropertyHandle>& Handle, const TSharedRef<SWidget>& Value, const FText& Name = FText::GetEmpty());
}
