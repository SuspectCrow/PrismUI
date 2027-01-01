#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SComboButton;
class SEditableTextBox;
class UPrismTheme;
struct FPrismNewToken;

/**
 * The small form that adds a token to a theme: its kind, its name, the theme it goes to and, for an alias, the token it
 * follows. In the Token Editor the name can be one the theme has from a parent, and a list beside it offers those; for a
 * field of the Details panel (bFixedTable) it must be new, or the field's value would go to everything that uses the name.
 */
class SPrismCreateToken : public SCompoundWidget
{
public:
	DECLARE_DELEGATE_OneParam(FOnCreate, const FPrismNewToken&);

	SLATE_BEGIN_ARGS(SPrismCreateToken) : _Table(0), _bFixedTable(false), _Target(nullptr) {}
		SLATE_ARGUMENT(int32, Table)
		/** For a field that takes one kind: the form does not ask for it. */
		SLATE_ARGUMENT(bool, bFixedTable)
		SLATE_ARGUMENT(FString, Name)
		/** The themes the token can go to, and the one that is chosen first. */
		SLATE_ARGUMENT(TArray<UPrismTheme*>, Targets)
		SLATE_ARGUMENT(UPrismTheme*, Target)
		/** The other themes at hand, whose names are offered. With bFixedTable: where the name must be free, beside Targets. */
		SLATE_ARGUMENT(TArray<UPrismTheme*>, Themes)
		SLATE_EVENT(FOnCreate, OnCreate)
		/** The Cancel button, or Escape. */
		SLATE_EVENT(FSimpleDelegate, OnCancel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	TSharedRef<SWidget> GetNameBox() const;
	/** Opens the list of names. Null with bFixedTable. */
	TSharedPtr<SComboButton> GetSuggestionButton() const { return SuggestionButton; }
	void SetName(const FString& Name);
	/** Why it cannot be made yet. Empty when it can. */
	FText GetProblem() const;
	/** What Create does to a name the theme has from a parent. Empty for a new one. */
	FText GetNote() const;
	/** The names the list beside the name offers now. Empty with bFixedTable. */
	TArray<FName> GetSuggestions() const;
	/** What the Asset box offers. */
	const UClass* GetAssetClass() const { return AssetClass; }
	void SetKind(int32 InTable, bool bInAlias);
	void SetTarget(UPrismTheme* InTarget);
	void Create();

	//~ Begin SWidget
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& KeyEvent) override;
	//~ End SWidget

private:
	TSharedRef<SWidget> MakeKindMenu();
	TSharedRef<SWidget> MakeThemeMenu();
	TSharedRef<SWidget> MakeNameRow();
	TSharedRef<SWidget> MakeSuggestions();
	/** Opens the list with a search, which takes the focus. */
	FReply OpenSuggestions(const FString& Search);
	FName GetToken() const;
	/** Makes the asset's box again when another kind or name takes another class of asset. */
	void FillAsset();
	/** The one that was picked, or else the one the theme has from a parent. */
	FSoftObjectPath GetAsset() const;

	int32 Table = 0;
	bool bAlias = false;
	FName AliasOf;
	/** Unset until the person picks one or clears the box. */
	TOptional<FSoftObjectPath> Asset;
	const UClass* AssetClass = nullptr;
	bool bFixedTable = false;
	/** What the list of names is opened with. */
	FString SuggestionSearch;
	TSharedPtr<SComboButton> SuggestionButton;
	TWeakPtr<SWidget> SuggestionSearchBox;
	TSharedPtr<SBox> AssetSlot;
	TSharedPtr<SComboButton> AliasButton;
	TArray<TWeakObjectPtr<UPrismTheme>> Targets;
	TArray<TWeakObjectPtr<UPrismTheme>> Themes;
	TWeakObjectPtr<UPrismTheme> Target;
	FString Name;
	FOnCreate OnCreate;
	FSimpleDelegate OnCancel;
	TSharedPtr<SEditableTextBox> NameBox;
};
