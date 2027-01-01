#include "Styles/PrismNamedStyle.h"

#include "Components/Widget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "PrismUIModule.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismToggleStyle.h"

void FPrismNamedStyle::Resolve(const UWidget& Widget, const UPrismStyleAsset* Own, FName Name, const FPrismDefaultStyle& Default, bool bUseDefault)
{
	const bool bFound = !Own && ((!Name.IsNone() && Find(Widget, Name, *Default.StyleClass, /*bIsDefault*/ false))
		|| (bUseDefault && !Default.Name.IsNone() && Name != Default.Name && Find(Widget, Default.Name, *Default.StyleClass, /*bIsDefault*/ true)));
	if (!bFound)
	{
		Reset();
	}
	CheckKind(Widget, Own ? Own : Asset.Get(), Default);
}

void FPrismNamedStyle::Reset()
{
	Asset = nullptr;
	bDefault = false;
}

bool FPrismNamedStyle::Find(const UWidget& Widget, FName Name, const UClass& StyleClass, bool bIsDefault)
{
	const UPrismTheme* Theme = FPrismThemeRegistry::ResolveTheme(&Widget);
	const TSoftObjectPtr<UPrismStyleAsset>* Entry = Theme->FindStyle(Name);
	FName& Warned = bIsDefault ? WarnedDefault : WarnedName;
	FString Problem;
	if (!Entry || Entry->IsNull())
	{
		if (bIsDefault)
		{
			return false;
		}
		Problem = Entry ? FString::Printf(TEXT("Result=EmptyStyle Theme=%s: the theme's entry has no asset"), *Theme->GetName())
			: FString::Printf(TEXT("Result=UnknownStyle Theme=%s: not in this theme's Styles list"), *Theme->GetName());
	}
	else if (UPrismStyleAsset* Loaded = Entry->Get())
	{
		if (Loaded->IsA(&StyleClass))
		{
			Asset = Loaded;
			bDefault = bIsDefault;
			Warned = NAME_None;
			return true;
		}
		Problem = FString::Printf(TEXT("Result=WrongKind Asset=%s: the widget needs a %s"), *Loaded->GetPathName(), *StyleClass.GetName());
	}
	else
	{
		// Still loading: the theme's load tells its widgets when it arrives.
		return true;
	}

	if (Warned != Name)
	{
		Warned = Name;
		UE_LOG(LogPrismUI, Warning, TEXT("[Style] Widget=%s Name=%s %s. It keeps the look it has without the name."), *Widget.GetName(), *Name.ToString(), *Problem);
	}
	return false;
}

void FPrismNamedStyle::CheckKind(const UWidget& Widget, const UPrismStyleAsset* Used, const FPrismDefaultStyle& Default)
{
	const UPrismToggleStyle* Toggle = Default.Kind.IsSet() ? Cast<UPrismToggleStyle>(Used) : nullptr;
	if (!Toggle || Toggle->Kind == *Default.Kind)
	{
		WarnedKind = nullptr;
	}
	else if (WarnedKind != Toggle)
	{
		WarnedKind = Toggle;
		UE_LOG(LogPrismUI, Warning, TEXT("[Style] Widget=%s Style=%s Result=OtherKind: the style's Kind is %s, the control is a %s. It is used all the same."), *Widget.GetName(),
			*Toggle->GetName(), *UEnum::GetDisplayValueAsText(Toggle->Kind).ToString(), *UEnum::GetDisplayValueAsText(*Default.Kind).ToString());
	}
}
