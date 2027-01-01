#pragma once

#include "CoreMinimal.h"
#include "Tokens/PrismTokenKind.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class FPrismTokenField;
class ITableRow;
class SBox;
class SSearchBox;
class SWidgetSwitcher;
class STableViewBase;
struct FPrismNewToken;

/** A line of the picker: a group's heading, or a token with what the theme holds for it. */
struct FPrismPickerItem
{
	/** None for a heading. */
	FName Token;
	FText Heading;
	FPrismTokenPreview Preview;
	/** A few words at the end of the line, which also stand in for a value that is not there. */
	FText Note;
	/** The group's largest number, which fills the bar. */
	float BarScale = 0.f;

	bool IsHeading() const { return Token.IsNone(); }
};
using FPrismPickerItemPtr = TSharedPtr<FPrismPickerItem>;

namespace PrismTokenPicker
{
	/**
	 * The picker's lines: tokens grouped by the first part of their name (Text.Primary is in Text). Tokens that would be
	 * alone in their group come first, under General. Search leaves the names that contain every word of it.
	 */
	TArray<FPrismPickerItemPtr> MakeItems(const FPrismTokenKind& Kind, const UPrismTheme& Theme, const FString& Search);
	/** The same of these tokens alone. */
	TArray<FPrismPickerItemPtr> MakeItems(const FPrismTokenKind& Kind, const UPrismTheme& Theme, const FString& Search, const TArray<FName>& Tokens);

	/** The token one before or after another, over headings. None: the first or the last. Null past the end. */
	FPrismPickerItemPtr FindNext(const TArray<FPrismPickerItemPtr>& Items, const FPrismPickerItemPtr& From, int32 Direction);

	/** A token's name and value, or a group's heading. */
	TSharedRef<SWidget> MakeLine(const FPrismPickerItem& Item);
}

/**
 * The menu a token is chosen from: search, groups and each token's value in the theme. Arrow keys and Enter work while the
 * search has the focus. The token under the mouse or reached with an arrow key is tried on the selected objects until one is
 * chosen; its owner ends the try when the menu closes. The line at the bottom takes the token away again.
 */
class SPrismTokenPicker : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTokenPicker) : _bInWindow(false) {}
		SLATE_ARGUMENT(TSharedPtr<FPrismTokenField>, Field)
		/** A token was chosen or taken away: close the menu. */
		SLATE_EVENT(FSimpleDelegate, OnDone)
		/** Part of a window that stays: as large as its place, and what was only tried goes when the mouse leaves. */
		SLATE_ARGUMENT(bool, bInWindow)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	virtual void OnMouseLeave(const FPointerEvent& Event) override;

	/** What takes the focus when the menu opens. */
	TSharedRef<SWidget> GetSearchBox() const;

	/** Moves the choice by one token, over headings, and tries it. */
	void MoveChoice(int32 Direction);

	/** The page that adds a token to the theme without leaving the field, or the list again. */
	void ShowCreate(bool bShow);
	/** Makes a token with the value the field has now and gives it to the field, as one undo step. */
	void Create(const FPrismNewToken& New);

private:
	/** The + beside the search. */
	TSharedRef<SWidget> MakeCreateButton();
	void Refresh(const FString& Search);
	void Choose(FPrismPickerItemPtr Item);
	/** Selects a token's line and brings it into view. */
	void Show(const FPrismPickerItemPtr* Item);
	/** Makes a token the one Enter takes and shows it on the selected objects. */
	void Try(const FPrismPickerItemPtr& Item);
	/** Only a mouse that moved: a list that scrolls under a resting one is the arrow keys' doing. */
	void OnRowMouseMove(const FPrismPickerItemPtr& Item, const FVector2D& Cursor);
	FReply OnSearchKeyDown(const FGeometry& Geometry, const FKeyEvent& Event);
	TSharedRef<ITableRow> MakeRow(FPrismPickerItemPtr Item, const TSharedRef<STableViewBase>& Table);
	TSharedRef<SWidget> MakeDetachLine();

	TSharedPtr<FPrismTokenField> Field;
	FSimpleDelegate OnDone;
	/** The token when the menu opened or the last one chosen, whatever is tried since. */
	FName Current;
	bool bInWindow = false;
	FVector2D LastCursor = FVector2D::ZeroVector;
	TArray<FPrismPickerItemPtr> Items;
	TSharedPtr<SListView<FPrismPickerItemPtr>> List;
	TSharedPtr<SSearchBox> SearchBox;
	/** The list, and the form of a new token. */
	TSharedPtr<SWidgetSwitcher> Pages;
	TSharedPtr<SBox> Form;
};
