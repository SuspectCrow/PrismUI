#include "Themes/PrismTokenSuggestions.h"

#include "Core/PrismTheme.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismStyleAsset.h"
#include "Themes/PrismThemeFamily.h"
#include "Themes/PrismThemeTokens.h"

#define LOCTEXT_NAMESPACE "PrismTokenEditor"

namespace PrismTokenSuggestionsPrivate
{
	bool HoldsStyles(const FPrismTokenTable& Table)
	{
		return Table.AssetClass == UPrismStyleAsset::StaticClass();
	}
}

TArray<FName> PrismTokenSuggestions::GetNames(const FPrismTokenTable& Table, const UPrismTheme& Target, TConstArrayView<const UPrismTheme*> Others)
{
	TArray<const UPrismTheme*> Themes = { &Target, UPrismTheme::GetBuiltInTheme() };
	Themes.Append(Others.GetData(), Others.Num());
	TArray<FName> Names = PrismThemeTokens::GetTokens(Table, Themes);
	if (PrismTokenSuggestionsPrivate::HoldsStyles(Table))
	{
		for (const FPrismDefaultStyle& Default : PrismDefaultStyles::GetAll())
		{
			Names.AddUnique(Default.Name);
		}
		Names.Sort(FNameLexicalLess());
	}
	Names.RemoveAll([&](FName Name) { return PrismThemeTokens::GetSource(Table, Target, Name) == EPrismTokenSource::Own; });
	return Names;
}

FText PrismTokenSuggestions::GetStatus(const FPrismTokenTable& Table, const UPrismTheme& Target, FName Token)
{
	if (const UPrismTheme* Parent = PrismThemeTokens::FindParentWith(Table, Target, Token))
	{
		return FText::Format(LOCTEXT("InheritedFrom", "Inherited from {0}"), PrismThemeFamily::GetTitle(*Parent));
	}
	return PrismTokenSuggestionsPrivate::HoldsStyles(Table) && PrismDefaultStyles::Find(Token) ? LOCTEXT("NotSetStyle", "Not set: built-in look") : LOCTEXT("NotSet", "Not set");
}

const UClass* PrismTokenSuggestions::GetAssetClass(const FPrismTokenTable& Table, FName Token)
{
	const FPrismDefaultStyle* Default = PrismTokenSuggestionsPrivate::HoldsStyles(Table) ? PrismDefaultStyles::Find(Token) : nullptr;
	return Default ? Default->StyleClass : Table.AssetClass;
}

#undef LOCTEXT_NAMESPACE
