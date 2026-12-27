#pragma once

#include "CoreMinimal.h"

class UPrismTheme;
class USoundBase;

/** What a theme holds for a token, as the editor shows it. */
struct FPrismTokenPreview
{
	/** False: the theme does not have the token, so whatever uses it falls back. */
	bool bFound = false;
	/** The value in a few words: "40", "4C8DFF", "16 / 24 Regular", an asset's name. */
	FText Text;
	TOptional<FLinearColor> Color;
	TOptional<float> Number;
	/** For an alias, the token it takes its value from. */
	FName AliasOf;
	/** For a sound token, the sound it plays. */
	TSoftObjectPtr<USoundBase> Sound;
};

/** One kind of token: the list that offers it, what to call it, and how a theme is asked for it. */
struct FPrismTokenKind
{
	/** The function of UPrismThemeLibrary that a property names in its GetOptions metadata. */
	const TCHAR* Options;
	TArray<FName> (*GetTokens)();
	FText Name;
	TFunction<bool(const UPrismTheme&, FName)> Has;
	/** Fills in the value of a token the theme has. */
	TFunction<void(const UPrismTheme&, FName, FPrismTokenPreview&)> Describe;
	/** A name the built-in theme has is reported once, for the theme that lacks it, and not for everything that uses it. */
	bool bThemeReportsBuiltIn = true;
};

namespace PrismTokens
{
	/** The kind of token an FName property holds, by its token list. Null for any other property. */
	const FPrismTokenKind* FindKind(const FProperty& Property);
	/** By the function of UPrismThemeLibrary that lists it. */
	const FPrismTokenKind* FindKind(const TCHAR* Options);
	/** The styles of every widget. No property holds this kind: each takes the styles of one widget. */
	FPrismTokenKind MakeStyleKind();

	/** Tokens whose names start alike: Text.Primary and Text.Secondary are in Text. */
	struct FGroup
	{
		FString Name;
		TArray<FName> Tokens;
	};
	/** In the order of the tokens. Those that would be alone in their group are in Alone instead. */
	TArray<FGroup> GroupByName(const TArray<FName>& Tokens, TArray<FName>& Alone);

	/** The name contains every one of the words, in any case. */
	bool MatchesWords(FName Token, const TArray<FString>& Words);

	FPrismTokenPreview Describe(const FPrismTokenKind& Kind, const UPrismTheme& Theme, FName Token);

	/** The theme an edited object is shown with: a theme itself, a widget's own (the designer's preview theme too), else the project's default. */
	const UPrismTheme& FindThemeFor(const UObject* Object);

	/** sRGB hex without the #, as Figma shows it: RRGGBB, or RRGGBBAA for a colour that is not opaque. */
	FString ToHex(const FLinearColor& Color);

	/** Reads RGB, RRGGBB or RRGGBBAA, with or without a #. Unset for anything else. */
	TOptional<FLinearColor> FromHex(const FString& Text);
}
