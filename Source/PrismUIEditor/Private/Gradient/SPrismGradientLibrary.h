#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class FPrismGradientModel;
struct FAssetData;
struct FPrismGradientView;

/** A gradient to choose: a preset asset or a name of the theme. */
struct FPrismGradientChoice
{
	FText Name;
	FText Tooltip;
	TSharedPtr<FPrismGradientModel> Model;
	/** One of the two. */
	FSoftObjectPath Preset;
	FName Token;
};

/** A page of the gradient window: gradients made before, each with its colours. A click draws that one instead of the stops. */
class SPrismGradientLibrary : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismGradientLibrary) : _bTokens(false) {}
		/** The theme's gradients. Off: the project's preset assets. */
		SLATE_ARGUMENT(bool, bTokens)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientView>& InView);
	/** Looks for the gradients again: a preset saved a moment ago, another theme. */
	void Refresh();
	const TArray<TSharedPtr<FPrismGradientChoice>>& GetChoices() const { return Shown; }
	void Choose(TSharedPtr<FPrismGradientChoice> Choice);

private:
	using FChoicePtr = TSharedPtr<FPrismGradientChoice>;
	bool IsCurrent(const FPrismGradientChoice& Choice) const;
	void Filter();
	TSharedRef<ITableRow> MakeRow(FChoicePtr Choice, const TSharedRef<STableViewBase>& Table);

	TSharedPtr<FPrismGradientView> View;
	bool bTokens = false;
	FString Search;
	TArray<FChoicePtr> All;
	TArray<FChoicePtr> Shown;
	TSharedPtr<SListView<FChoicePtr>> List;
};
