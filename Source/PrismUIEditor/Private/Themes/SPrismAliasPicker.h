#pragma once

#include "CoreMinimal.h"
#include "Themes/SPrismNamePicker.h"

class UPrismTheme;
struct FPrismTokenTable;

/** The menu that asks which token an alias takes its value from: search, groups and values, as in the Details panel's picker. */
class SPrismAliasPicker : public SCompoundWidget
{
public:
	using FOnChosen = SPrismNamePicker::FOnChosen;

	SLATE_BEGIN_ARGS(SPrismAliasPicker) {}
		SLATE_EVENT(FOnChosen, OnChosen)
		/** For a token that is an alias now: gives it a value of its own. Unbound: no line for it. */
		SLATE_EVENT(FSimpleDelegate, OnDetach)
	SLATE_END_ARGS()

	/** Token: the one that gets the alias, None for one that is not there yet. What leads to it is not offered. */
	void Construct(const FArguments& InArgs, const FPrismTokenTable& InTable, const UPrismTheme& InTheme, FName InToken);

	TSharedRef<SWidget> GetSearchBox() const { return Names->GetSearchBox(); }
	const TArray<FPrismPickerItemPtr>& GetItems() const { return Names->GetItems(); }

private:
	TSharedPtr<SPrismNamePicker> Names;
};
