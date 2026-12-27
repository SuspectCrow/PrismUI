#pragma once

#include "CoreMinimal.h"
#include "Themes/PrismTokenEditorModel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

/** The table of the Token Editor: a row for each token in its group, a column for each theme. */
class SPrismTokenTable : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTokenTable) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismTokenEditorModel>& InModel);

	/** The theme of a column. Null for the name's and for the one that adds others. */
	static UPrismTheme* FindColumnTheme(const FPrismTokenEditorModel& Model, FName ColumnId);
	static const FName NameColumn;

private:
	void OnRowsChanged();
	void MakeColumns();
	SHeaderRow::FColumn::FArguments MakeThemeColumn(UPrismTheme& Theme) const;
	TSharedRef<SWidget> MakeColumnMenu(TWeakObjectPtr<UPrismTheme> Theme) const;
	/** Shows and hides themes, and makes new ones. */
	TSharedRef<SWidget> MakeAddMenu() const;

	TSharedPtr<FPrismTokenEditorModel> Model;
	TSharedPtr<SHeaderRow> Header;
	TSharedPtr<SListView<FPrismTokenRowPtr>> List;
};
