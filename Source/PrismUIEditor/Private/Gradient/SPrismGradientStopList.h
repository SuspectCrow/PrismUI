#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FMenuBuilder;
class FPrismGradientEditSession;
class FUICommandList;
class SVerticalBox;
struct FPrismGradientView;

/**
 * The stops of a gradient as rows: position, colour or token, opacity and a bin. A click selects a row (Shift and Ctrl
 * add more); the right-click menu and the keys act on the selected ones.
 */
class SPrismGradientStopList : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismGradientStopList) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientEditSession>& InSession);
	/** New rows when the number of stops changed. */
	void Refresh();
	/** Copy, Paste, Duplicate and Delete. */
	void BindCommands(FUICommandList& Commands);
	/** The menu of the selected stops, or without any the actions for all of them. */
	void OpenMenu(const FPointerEvent& Click);

private:
	TSharedPtr<FPrismGradientEditSession> GetSession() const;
	bool CanEdit() const;
	/** Editing is on and removing Count stops leaves at least one. */
	bool CanRemove(int32 Count) const;
	bool HasSelection() const;
	TSharedRef<SWidget> MakeRow(int32 Index);
	TSharedRef<SWidget> MakePosition(int32 Index);
	TSharedRef<SWidget> MakeColor(int32 Index);
	TSharedRef<SWidget> MakeOpacity(int32 Index);

	void DuplicateStops(TArray<int32> Indices);
	void RemoveStops(TArray<int32> Indices);
	/** Puts the stops at Indices on the clipboard, every stop when Indices is empty. Allowed while editing is off: a preset's stops can be copied too. */
	void CopyStops(TArray<int32> Indices);
	/** Adds the clipboard's stops to this gradient, or with bReplace puts them in place of its stops; one undo step. */
	void PasteStops(bool bReplace);

	TSharedPtr<FPrismGradientView> View;
	TSharedPtr<SVerticalBox> Rows;
	int32 RowCount = INDEX_NONE;
};
