#pragma once

#include "CoreMinimal.h"
#include "EditorUndoClient.h"
#include "Themes/PrismThemeTokens.h"

/** A line of the Token Editor: a group's heading or a token. */
struct FPrismTokenRow
{
	/** None for a heading. */
	FName Token;
	/** The group a heading opens and closes, and how many tokens it has. */
	FString Group;
	int32 Count = 0;

	bool IsHeading() const { return Token.IsNone(); }
};
using FPrismTokenRowPtr = TSharedPtr<FPrismTokenRow>;

/** What a column's theme is to the one the window was opened for. */
enum class EPrismColumnRole : uint8
{
	Current,
	/** The current theme takes values from it, directly or through another. */
	Parent,
	/** It takes values from the current theme. */
	Child,
	Other
};

/** What the Token Editor shows: the themes in its columns, the kind of token, the groups and the search. */
class FPrismTokenEditorModel : public TSharedFromThis<FPrismTokenEditorModel>, public FSelfRegisteringEditorUndoClient
{
public:
	explicit FPrismTokenEditorModel(UPrismTheme& InTheme);
	virtual ~FPrismTokenEditorModel() override;

	/** The theme the window was opened for. */
	UPrismTheme* GetTheme() const { return Theme.Get(); }

	TArray<UPrismTheme*> GetColumns() const;
	bool HasColumn(const UPrismTheme& Column) const;
	/** The opened theme's own column stays. */
	void ShowColumn(UPrismTheme& Column, bool bShow);

	EPrismColumnRole GetRole(const UPrismTheme& Column) const;
	/** A parent is only read here, so that work on a theme cannot change the one it stands on by mistake. */
	bool CanEdit(const UPrismTheme& Column) const { return GetRole(Column) != EPrismColumnRole::Parent; }
	TArray<UPrismTheme*> GetEditableColumns() const;

	const FPrismTokenTable& GetTable() const { return PrismThemeTokens::GetTables()[Table]; }
	int32 GetTableIndex() const { return Table; }
	void SetTable(int32 Index);
	/** The tokens of a kind the search leaves. */
	int32 CountTokens(int32 Index) const;

	/** Empty: every group. */
	const FString& GetGroup() const { return Group; }
	void SetGroup(const FString& Name);
	struct FGroupCount
	{
		FString Name;
		int32 Count = 0;
	};
	const TArray<FGroupCount>& GetGroups() const { return Groups; }
	static FText GetGroupTitle(const FString& Name);

	void SetSearch(const FString& Text);

	const TArray<FPrismTokenRowPtr>& GetRows() const { return Rows; }
	bool IsClosed(const FString& Name) const { return Closed.Contains(Name); }
	void ToggleGroup(const FString& Name);

	/** Adds a token to a theme and shows its row. One the parents have starts with their value. */
	void CreateToken(const FPrismNewToken& New);
	/** Whether a theme that can be edited here has the token itself. */
	bool CanDelete(FName Token) const;
	/** From every theme in a column that can be edited, as one undo step. */
	void DeleteToken(FName Token);
	/** The row made last, once: to bring it into view. */
	FName TakeNewToken();

	/** The cell whose value is too large for the table and is edited beside it. */
	void SelectCell(UPrismTheme* CellTheme, FName Token);
	UPrismTheme* GetCellTheme() const { return CellTheme.Get(); }
	FName GetCellToken() const { return CellToken; }

	/** The theme every Widget Blueprint is shown with while the window is open. Null: each its own. */
	void SetPreview(const UPrismTheme* Shown);
	/** One for the whole editor: another window or the status bar can have changed it. */
	const UPrismTheme* GetPreview() const;

	/** The themes changed since the window opened that are not saved, and the window's own. */
	void GetSaveable(TArray<UObject*>& Objects) const;

	/** Other rows, groups or a kind. */
	FSimpleMulticastDelegate OnRowsChanged;
	FSimpleMulticastDelegate OnColumnsChanged;
	/** A value changed somewhere. */
	FSimpleMulticastDelegate OnValuesChanged;
	FSimpleMulticastDelegate OnCellSelected;

	//~ Begin FEditorUndoClient
	virtual void PostUndo(bool bSuccess) override { HandleValuesChanged(); }
	virtual void PostRedo(bool bSuccess) override { HandleValuesChanged(); }
	//~ End FEditorUndoClient

private:
	void OnPropertyChanged(UObject* Object, FPropertyChangedEvent& Event);
	void HandleValuesChanged();
	/** The current theme first, then its parents from the nearest, the themes on top of it, and the others. */
	void SortColumns();
	/** Another parent, chosen in the Details: the columns follow. */
	void UpdateParents();
	void Rebuild();
	void SortByValue(TArray<FName>& Tokens) const;
	TArray<const UPrismTheme*> GetConstColumns() const;

	TWeakObjectPtr<UPrismTheme> Theme;
	TArray<TWeakObjectPtr<UPrismTheme>> Columns;
	/** The current theme's, as the columns show them. */
	TArray<TWeakObjectPtr<UPrismTheme>> Parents;
	TSet<TWeakObjectPtr<UPrismTheme>> Edited;
	int32 Table = 0;
	FString Group;
	TArray<FString> Words;
	TSet<FString> Closed;
	/** The tokens the rows were made of, before the search. */
	TArray<FName> Known;
	TArray<FGroupCount> Groups;
	TArray<FPrismTokenRowPtr> Rows;
	FName NewToken;
	TWeakObjectPtr<UPrismTheme> CellTheme;
	FName CellToken;
	/** The preview this window asked for last. */
	TWeakObjectPtr<const UPrismTheme> Preview;
};
