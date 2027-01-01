#pragma once

#include "CoreMinimal.h"
#include "Tokens/SPrismTokenPicker.h"

class UPrismTheme;
struct FPrismTokenTable;

/**
 * A menu of token names: search, groups and the value each has in one theme, as in the Details panel's picker. Arrow keys
 * and Enter work while the search has the focus.
 */
class SPrismNamePicker : public SCompoundWidget
{
public:
	DECLARE_DELEGATE_OneParam(FOnChosen, FName);
	DECLARE_DELEGATE_RetVal_OneParam(FText, FGetNote, FName);

	SLATE_BEGIN_ARGS(SPrismNamePicker) {}
		SLATE_ARGUMENT(TArray<FName>, Tokens)
		/** What the search starts with. */
		SLATE_ARGUMENT(FString, Search)
		/** A few words on a name, at the end of its line. */
		SLATE_EVENT(FGetNote, GetNote)
		SLATE_EVENT(FOnChosen, OnChosen)
		/** Escape. Unbound: the menu around it takes the key. */
		SLATE_EVENT(FSimpleDelegate, OnCancel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const FPrismTokenTable& InTable, const UPrismTheme& InTheme);

	/** What takes the focus when the menu opens. */
	TSharedRef<SWidget> GetSearchBox() const;
	const TArray<FPrismPickerItemPtr>& GetItems() const { return Items; }

	void Refresh(const FString& Search);
	/** Moves the choice by one name, over headings. */
	void MoveChoice(int32 Direction);
	/** Takes the name the arrow keys are on, or else the first one. */
	void ChooseCurrent();

private:
	FReply OnSearchKeyDown(const FGeometry& Geometry, const FKeyEvent& Event);
	void Choose(FPrismPickerItemPtr Item);

	const FPrismTokenTable* Table = nullptr;
	TWeakObjectPtr<const UPrismTheme> Theme;
	TArray<FName> Tokens;
	FGetNote GetNote;
	FOnChosen OnChosen;
	FSimpleDelegate OnCancel;
	TArray<FPrismPickerItemPtr> Items;
	TSharedPtr<SListView<FPrismPickerItemPtr>> List;
	TSharedPtr<SSearchBox> SearchBox;
};
