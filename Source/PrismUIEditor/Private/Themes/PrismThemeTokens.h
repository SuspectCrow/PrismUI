#pragma once

#include "CoreMinimal.h"
#include "UObject/UnrealType.h"

class FScopedTransaction;
class UPrismTheme;
struct FAssetData;
struct FPrismTokenKind;

/** One kind of token as a theme keeps it: a map of values and, for colours and numbers, one of aliases. */
struct FPrismTokenTable
{
	/** Colors, and Color for one of them. */
	FText Title;
	FText Single;
	/** What the theme is asked for: names, values in words. */
	const FPrismTokenKind* Kind = nullptr;
	/** Members of UPrismTheme. */
	const FMapProperty* Values = nullptr;
	const FMapProperty* Aliases = nullptr;
	/** For a value that is an asset: what it can be. */
	const UClass* AssetClass = nullptr;

	bool IsColor() const;
	bool IsNumber() const;
	bool IsStruct() const;
	/** An asset of more than one class. */
	bool IsIcon() const;
	/** For a value that is an asset: an icon takes a texture or a material. */
	bool CanHold(const FAssetData& Asset) const;
};

/** What a token about to be made is. */
struct FPrismNewToken
{
	int32 Table = 0;
	UPrismTheme* Theme = nullptr;
	FName Name;
	/** None for a token with a value of its own. */
	FName AliasOf;
	/** For a kind that holds an asset. */
	FSoftObjectPath Asset;
};

/** Where a theme has a token from. */
enum class EPrismTokenSource : uint8
{
	/** Neither the theme nor its parents have it. */
	Missing,
	Parent,
	Own
};

/** Reads and writes the tokens of theme assets by kind, for the Token Editor. */
namespace PrismThemeTokens
{
	/** In the order of the Token Editor's list. */
	const TArray<FPrismTokenTable>& GetTables();
	/** Null for a kind that is no table of its own: the styles of one widget. */
	const FPrismTokenTable* FindTable(const FPrismTokenKind& Kind);

	/** The names the themes and their parents have, sorted. */
	TArray<FName> GetTokens(const FPrismTokenTable& Table, TConstArrayView<const UPrismTheme*> Themes);

	EPrismTokenSource GetSource(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token);
	/** The parents have it too: without its own the theme would still know the token. */
	bool HasParentValue(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token);
	/** The nearest parent that has it, with a value or an alias. Null when none does. */
	const UPrismTheme* FindParentWith(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token);
	/** The value of the nearest theme that has one, not through aliases. Null when that one has an alias or none has the token. */
	const void* FindValue(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token);

	/** Whether a token takes its value from another, through any number of aliases. */
	bool LeadsTo(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token, FName Target);

	/** Empty when a token can have this name, else why not. Themes: where it must not exist yet. */
	FText FindNameProblem(const FPrismTokenTable& Table, TConstArrayView<const UPrismTheme*> Themes, const FString& Name);
	/** The same for a token that may take the place of a parent's: only a name the theme itself has is taken. */
	FText FindOwnNameProblem(const FPrismTokenTable& Table, const UPrismTheme& Theme, const FString& Name);

	/** Writes the theme's own value, in the place of an alias. Null: the kind's usual first value. */
	void SetValue(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token, const void* Value, EPropertyChangeType::Type Change = EPropertyChangeType::ValueSet);
	/** Whether a property of the theme is the map of a kind's values or aliases. */
	bool IsTokenMap(const FProperty& Property);

	/** One undo step. Value: what the token starts with when it is no alias and holds no asset. Nothing for an alias that would lead back to itself. */
	void Create(const FPrismNewToken& New, const void* Value = nullptr);
	/** The same, starting with what the theme's parents give it: what an alias of theirs leads to, not the alias. */
	void CreateOverParent(const FPrismNewToken& New);
	/** False, and nothing written, for an alias that would lead back to itself. */
	bool SetAlias(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token, FName Target);
	/**
	 * What the theme has for a token, its own or its parent's, as the text the Details panel copies for such a value. For an
	 * alias the name it follows. Empty when the token is missing.
	 */
	FString ExportToken(const FPrismTokenTable& Table, const UPrismTheme& Theme, FName Token);
	/** Writes such a text into the theme as one undo step. False, and nothing written, for a text of another kind. */
	bool ImportToken(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token, const FString& Text);
	/** Takes the theme's own value or alias away, so that the parent's counts again. */
	void Remove(const FPrismTokenTable& Table, UPrismTheme& Theme, FName Token);
}

/** Edits one token of one theme. All values between Begin and End are one undo step; outside them each is one of its own. */
class FPrismThemeTokenEdit
{
public:
	FPrismThemeTokenEdit(const FPrismTokenTable& InTable, UPrismTheme& InTheme, FName InToken);
	~FPrismThemeTokenEdit();
	UE_NONCOPYABLE(FPrismThemeTokenEdit)

	void Begin();
	void Set(const void* Value);
	void End();

private:
	FText GetTitle() const;

	const FPrismTokenTable& Table;
	TWeakObjectPtr<UPrismTheme> Theme;
	FName Token;
	TUniquePtr<FScopedTransaction> Transaction;
	bool bChanged = false;
};
