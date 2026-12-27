#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FPrismTokenEditorModel;
class SBox;
class SPrismCreateToken;
class SSearchBox;
class SVerticalBox;

/**
 * The Token Editor, Prism's counterpart of Figma's Variables window: the kinds and groups at the left, a table with a row
 * for each token and a column for each theme, and what does not fit in a cell at the right.
 */
class SPrismTokenEditor : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTokenEditor) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismTokenEditorModel>& InModel);

private:
	TSharedRef<SWidget> MakeTop();
	TSharedRef<SWidget> MakePreviewMenu();
	/** Over the table and not in a menu: a click elsewhere, which closes a menu, would lose what was typed. */
	void OpenCreate();
	void CloseCreate();
	void FillSide();

	TSharedPtr<FPrismTokenEditorModel> Model;
	TSharedPtr<SVerticalBox> Side;
	TSharedPtr<SSearchBox> SearchBox;
	TSharedPtr<SBox> CreateSlot;
	/** Null while the form is closed. */
	TSharedPtr<SPrismCreateToken> CreateForm;
};
