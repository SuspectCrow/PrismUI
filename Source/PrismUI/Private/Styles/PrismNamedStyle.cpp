#include "Styles/PrismNamedStyle.h"

#include "Components/Widget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "PrismUIModule.h"

void FPrismNamedStyle::Resolve(const UWidget& Widget, FName Name, const UClass& StyleClass)
{
	if (Name.IsNone())
	{
		Asset = nullptr;
		return;
	}

	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(&Widget);
	const TSoftObjectPtr<UPrismStyleAsset>* Entry = Theme->FindStyle(Name);
	FString Problem;
	if (!Entry)
	{
		Problem = FString::Printf(TEXT("Result=UnknownStyle Theme=%s: not in this theme's Styles list"), *Theme->GetName());
	}
	else if (Entry->IsNull())
	{
		Problem = FString::Printf(TEXT("Result=EmptyStyle Theme=%s: the theme's entry has no asset"), *Theme->GetName());
	}
	else if (UPrismStyleAsset* Loaded = Entry->Get())
	{
		if (Loaded->IsA(&StyleClass))
		{
			Asset = Loaded;
			WarnedName = NAME_None;
			return;
		}
		Problem = FString::Printf(TEXT("Result=WrongKind Asset=%s: the widget needs a %s"), *Loaded->GetPathName(), *StyleClass.GetName());
	}
	else
	{
		// Still loading: the theme's load tells its widgets when it arrives.
		return;
	}

	Asset = nullptr;
	if (WarnedName != Name)
	{
		WarnedName = Name;
		UE_LOG(LogPrismUI, Warning, TEXT("[Style] Widget=%s Name=%s %s. It keeps the look it has without the name."), *Widget.GetName(), *Name.ToString(), *Problem);
	}
}
