#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class SBox;
class SComboButton;
class SEditableTextBox;
class UPrismTheme;
struct FPrismNewToken;

/** The small form that adds a token to a theme: its kind, its name, the theme it goes to and, for an alias, the token it follows. */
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
		/** Where the name must be free, beside Targets. */
		SLATE_ARGUMENT(TArray<UPrismTheme*>, Themes)
		SLATE_EVENT(FOnCreate, OnCreate)
		/** The Cancel button, or Escape. */
		SLATE_EVENT(FSimpleDelegate, OnCancel)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	TSharedRef<SWidget> GetNameBox() const;
	void SetName(const FString& Name);
	/** Why it cannot be made yet. Empty when it can. */
	FText GetProblem() const;
	void Create();

	//~ Begin SWidget
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& KeyEvent) override;
	//~ End SWidget

private:
	TSharedRef<SWidget> MakeKindMenu();
	TSharedRef<SWidget> MakeThemeMenu();
	void FillAsset();
	void SetKind(int32 InTable, bool bInAlias);

	int32 Table = 0;
	bool bAlias = false;
	FName AliasOf;
	FSoftObjectPath Asset;
	/** The box of the asset, made again for another kind. */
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
