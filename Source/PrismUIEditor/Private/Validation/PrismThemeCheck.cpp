// PrismTokenCheck's checks of a theme itself.
#include "Validation/PrismTokenCheck.h"

#include "Core/PrismIcons.h"
#include "Core/PrismTheme.h"
#include "Engine/Font.h"
#include "Engine/Texture.h"
#include "Fonts/CompositeFont.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "Styles/PrismDefaultStyles.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismToggleStyle.h"

#define LOCTEXT_NAMESPACE "PrismTokenCheck"

namespace PrismThemeCheckPrivate
{
	using PrismTokenCheck::FIssue;

	/** What UPrismTheme reads: parents past this one, and aliases that lead further, are not looked at. */
	constexpr int32 MaxDepth = 8;
	/** Missing names listed in one message; the rest are counted. */
	constexpr int32 MaxNamesListed = 12;

	void Add(TArray<FIssue>& Issues, bool bError, const FText& Message)
	{
		Issues.AddUnique({ Message, bError });
	}

	/** The theme and its parents, nearest first, up to a loop. */
	TArray<const UPrismTheme*> GetChain(const UPrismTheme& Theme, TArray<FIssue>& Issues)
	{
		TArray<const UPrismTheme*> Chain;
		for (const UPrismTheme* Current = &Theme; Current; Current = Current->Parent)
		{
			if (Chain.Contains(Current))
			{
				Add(Issues, true, FText::Format(LOCTEXT("ParentLoop", "Parent: the parents lead back to {0}. Clear the Parent of one of them"), FText::FromString(Current->GetName())));
				break;
			}
			if (Chain.Num() == MaxDepth)
			{
				Add(Issues, true, FText::Format(LOCTEXT("ParentDepth", "Parent: more than {0} themes in a row. What {1} and its parents define is not used"), MaxDepth, FText::FromString(Current->GetName())));
				break;
			}
			Chain.Add(Current);
		}
		return Chain;
	}

	bool HasValue(const UPrismTheme& Theme, FName Name, const TMap<FName, FLinearColor>&)
	{
		FLinearColor Unused;
		return Theme.FindColor(Name, Unused);
	}

	bool HasValue(const UPrismTheme& Theme, FName Name, const TMap<FName, float>&)
	{
		float Unused = 0.f;
		return Theme.FindNumber(Name, Unused);
	}

	template <typename ValueType>
	void CheckAliases(const TArray<const UPrismTheme*>& Chain, TMap<FName, ValueType> UPrismTheme::* Values, TMap<FName, FName> UPrismTheme::* Aliases,
		const FText& AliasList, const FText& ValueList, TArray<FIssue>& Issues)
	{
		const UPrismTheme& Theme = *Chain[0];
		TArray<FName> Names;
		(Theme.*Aliases).GetKeys(Names);
		for (const FName Name : Names)
		{
			if ((Theme.*Values).Contains(Name))
			{
				Add(Issues, false, FText::Format(LOCTEXT("AliasHidden", "{0}: {1} is in {2} too, and the value there is used. Remove one of the two"), AliasList, FText::FromName(Name), ValueList));
			}
		}

		// A parent's alias can lead astray in this theme only: this theme's own aliases come before the parent's values.
		for (int32 Index = 1; Index < Chain.Num(); ++Index)
		{
			TArray<FName> Inherited;
			(Chain[Index]->*Aliases).GetKeys(Inherited);
			for (const FName Name : Inherited)
			{
				if (HasValue(*Theme.Parent, Name, Theme.*Values))
				{
					Names.AddUnique(Name);
				}
			}
		}

		for (const FName Name : Names)
		{
			if (HasValue(Theme, Name, Theme.*Values))
			{
				continue;
			}
			// Follow it as the theme does, to say where it ends.
			FName End = Name;
			bool bNowhere = false;
			for (int32 Depth = 0; Depth <= MaxDepth && !bNowhere; ++Depth)
			{
				const FName* Next = nullptr;
				for (int32 Index = 0; Index < Chain.Num() && !Next; ++Index)
				{
					Next = (Chain[Index]->*Aliases).Find(End);
				}
				bNowhere = !Next || Next->IsNone();
				End = bNowhere ? End : *Next;
			}
			Add(Issues, true, bNowhere
				? FText::Format(LOCTEXT("AliasNowhere", "{0}: {1} leads to {2}, which has no value in the theme"), AliasList, FText::FromName(Name), FText::FromName(End))
				: FText::Format(LOCTEXT("AliasLoop", "{0}: {1} goes round in a loop, or through more than {2} names, and never reaches a value"), AliasList, FText::FromName(Name), MaxDepth));
		}
	}

	/** An entry's asset. An empty entry says what EmptyText does, or nothing when that is empty; an asset that is gone is an error. */
	template <typename AssetType>
	AssetType* LoadEntry(const FText& List, FName Name, const TSoftObjectPtr<AssetType>& Entry, bool bEmptyIsError, const FText& EmptyText, TArray<FIssue>& Issues)
	{
		if (Entry.IsNull())
		{
			if (!EmptyText.IsEmpty())
			{
				Add(Issues, bEmptyIsError, FText::Format(LOCTEXT("EmptyEntry", "{0}: {1} has no asset. {2}"), List, FText::FromName(Name), EmptyText));
			}
			return nullptr;
		}
		AssetType* Asset = Entry.LoadSynchronous();
		if (!Asset)
		{
			Add(Issues, true, FText::Format(LOCTEXT("MissingAsset", "{0}: the asset of {1}, {2}, is not there, or is of another kind"), List, FText::FromName(Name), FText::FromString(Entry.ToString())));
		}
		return Asset;
	}

	/** Whether text is drawn in the typeface asked for. A font with a single typeface, whatever its name, has nothing else for Regular. */
	bool HasTypeface(const UFont& Font, FName Typeface)
	{
		static const FName Regular = FPrismTypography().Typeface;
		const FCompositeFont* Composite = Font.GetCompositeFont();
		return UPrismTheme::FontHasTypeface(&Font, Typeface) || (Typeface == Regular && Composite && Composite->DefaultTypeface.Fonts.Num() == 1);
	}

	/** The names the plugin's widgets and styles use, which the theme and its parents lack. */
	void CheckRequired(const UPrismTheme& Theme, void (UPrismTheme::* Getter)(TArray<FName>&) const, const FText& List, TArray<FIssue>& Issues)
	{
		TArray<FName> Missing;
		TArray<FName> Has;
		(UPrismTheme::GetBuiltInTheme()->*Getter)(Missing);
		(Theme.*Getter)(Has);
		Missing.RemoveAll([&Has](FName Name) { return Has.Contains(Name); });
		if (Missing.IsEmpty())
		{
			return;
		}
		TArray<FText> Listed;
		for (int32 Index = 0; Index < FMath::Min(Missing.Num(), MaxNamesListed); ++Index)
		{
			Listed.Add(FText::FromName(Missing[Index]));
		}
		if (Missing.Num() > MaxNamesListed)
		{
			Listed.Add(FText::Format(LOCTEXT("AndMore", "and {0} more"), Missing.Num() - MaxNamesListed));
		}
		Add(Issues, false, FText::Format(LOCTEXT("Required", "{0}: names that Prism widgets use are missing: {1}. Set a Parent that has them, such as UI_PrismThemeDark, or add them"),
			List, FText::Join(LOCTEXT("Comma", ", "), Listed)));
	}

	void CheckText(const UPrismTheme& Theme, TArray<FIssue>& Issues)
	{
		const FText FontList = LOCTEXT("Fonts", "Fonts");
		for (const auto& [Name, Family] : Theme.Fonts)
		{
			const UFont* Font = LoadEntry(FontList, Name, Family.Font, false, LOCTEXT("EmptyFont", "Its texts use the engine's default font"), Issues);
			if (Font && !HasTypeface(*Font, Family.DefaultTypeface))
			{
				Add(Issues, false, FText::Format(LOCTEXT("DefaultTypeface", "Fonts: the Default Typeface of {0}, {1}, is not in {2}"), FText::FromName(Name),
					FText::FromName(Family.DefaultTypeface), FText::FromString(Font->GetName())));
			}
		}

		// A text style of a parent counts too when this theme gives its family another font.
		TArray<FName> Styles;
		Theme.GetTypographyTokens(Styles);
		for (const FName Name : Styles)
		{
			const FPrismTypography* Style = Theme.FindTypography(Name);
			if (!Theme.Typography.Contains(Name) && !Theme.Fonts.Contains(Style->FontFamily))
			{
				continue;
			}
			const FPrismFontFamily* Family = Theme.FindFont(Style->FontFamily);
			if (!Family)
			{
				Add(Issues, true, FText::Format(LOCTEXT("NoFamily", "Typography: the Font Family of {0}, {1}, is not in Fonts. The text uses the engine's default font"), FText::FromName(Name),
					FText::FromName(Style->FontFamily)));
				continue;
			}
			const UFont* Font = Family->Font.LoadSynchronous();
			if (Font && !HasTypeface(*Font, Style->Typeface))
			{
				Add(Issues, false, FText::Format(LOCTEXT("NoTypeface", "Typography: the Typeface of {0}, {1}, is not in {2}. {3} is used"), FText::FromName(Name), FText::FromName(Style->Typeface),
					FText::FromString(Font->GetName()), FText::FromName(Family->DefaultTypeface)));
			}
		}
	}

	/** A style under a name that widgets look for by themselves. */
	void CheckDefaultStyle(const UPrismStyleAsset& Style, const FPrismDefaultStyle& Default, TArray<FIssue>& Issues)
	{
		if (!Style.IsA(Default.StyleClass))
		{
			Add(Issues, false, FText::Format(LOCTEXT("DefaultStyleClass", "Styles: {0} is a {1}, and the widgets that use it need a {2}. They keep their built-in look"), FText::FromName(Default.Name),
				Style.GetClass()->GetDisplayNameText(), Default.StyleClass->GetDisplayNameText()));
			return;
		}
		const UPrismToggleStyle* Toggle = Default.Kind.IsSet() ? Cast<UPrismToggleStyle>(&Style) : nullptr;
		if (Toggle && Toggle->Kind != *Default.Kind)
		{
			Add(Issues, false, FText::Format(LOCTEXT("DefaultStyleKind", "Styles: the Kind of {0}'s style {1} is {2}, and its control is a {3}. Set the Kind, or use another style"), FText::FromName(Default.Name),
				FText::FromString(Style.GetName()), UEnum::GetDisplayValueAsText(Toggle->Kind), UEnum::GetDisplayValueAsText(*Default.Kind)));
		}
	}

	void CheckAssets(const UPrismTheme& Theme, TArray<FIssue>& Issues)
	{
		const FText IconList = LOCTEXT("Icons", "Icons");
		for (const auto& [Name, Entry] : Theme.Icons)
		{
			const UObject* Icon = LoadEntry(IconList, Name, Entry, true, LOCTEXT("EmptyIcon", "It is drawn as a checkerboard"), Issues);
			const UMaterialInterface* Material = Cast<UMaterialInterface>(Icon);
			if (Material && !PrismIcons::IsUIMaterial(*Material))
			{
				Add(Issues, true, FText::Format(LOCTEXT("IconDomain", "Icons: {0}'s material {1} is drawn as a checkerboard. Set its Material Domain to User Interface"), FText::FromName(Name),
					FText::FromString(Icon->GetName())));
			}
			else if (Icon && !Material && !Icon->IsA<UTexture>())
			{
				Add(Issues, true, FText::Format(LOCTEXT("IconKind", "Icons: {0} is a {1} and is drawn as a checkerboard. It needs a texture or a User Interface material"), FText::FromName(Name),
					Icon->GetClass()->GetDisplayNameText()));
			}
		}
		for (const auto& [Name, Entry] : Theme.Sounds)
		{
			// An empty entry is how a theme silences a sound of its parent.
			LoadEntry(LOCTEXT("Sounds", "Sounds"), Name, Entry, false, FText::GetEmpty(), Issues);
		}
		for (const auto& [Name, Entry] : Theme.Gradients)
		{
			LoadEntry(LOCTEXT("Gradients", "Gradients"), Name, Entry, false, LOCTEXT("EmptyGradient", "Fills that name it draw their own colours"), Issues);
		}
		for (const auto& [Name, Entry] : Theme.Styles)
		{
			const UPrismStyleAsset* Style = LoadEntry(LOCTEXT("Styles", "Styles"), Name, Entry, false, LOCTEXT("EmptyStyle", "Widgets that name it keep the look they have without it"), Issues);
			const FPrismDefaultStyle* Default = PrismDefaultStyles::Find(Name);
			if (Style && Default)
			{
				CheckDefaultStyle(*Style, *Default, Issues);
			}
		}
	}
}

void PrismTokenCheck::CheckTheme(const UPrismTheme& Theme, TArray<FIssue>& OutIssues)
{
	using namespace PrismThemeCheckPrivate;
	const TArray<const UPrismTheme*> Chain = GetChain(Theme, OutIssues);
	CheckAliases(Chain, &UPrismTheme::Colors, &UPrismTheme::ColorAliases, LOCTEXT("ColorAliases", "Color Aliases"), LOCTEXT("Colors", "Colors"), OutIssues);
	CheckAliases(Chain, &UPrismTheme::Numbers, &UPrismTheme::NumberAliases, LOCTEXT("NumberAliases", "Number Aliases"), LOCTEXT("Numbers", "Numbers"), OutIssues);
	CheckText(Theme, OutIssues);
	CheckAssets(Theme, OutIssues);
	const UPrismTheme* Themes[] = { &Theme };
	CheckTokens(Theme, Themes, FText::GetEmpty(), OutIssues);

	// Sounds and styles are not here: without them widgets are silent and have the look of their Variant, which is allowed.
	CheckRequired(Theme, &UPrismTheme::GetColorTokens, LOCTEXT("Colors", "Colors"), OutIssues);
	CheckRequired(Theme, &UPrismTheme::GetNumberTokens, LOCTEXT("Numbers", "Numbers"), OutIssues);
	CheckRequired(Theme, &UPrismTheme::GetFontTokens, LOCTEXT("Fonts", "Fonts"), OutIssues);
	CheckRequired(Theme, &UPrismTheme::GetTypographyTokens, LOCTEXT("Typography", "Typography"), OutIssues);
	CheckRequired(Theme, &UPrismTheme::GetShadowTokens, LOCTEXT("Shadows", "Shadows"), OutIssues);
	CheckRequired(Theme, &UPrismTheme::GetEasingTokens, LOCTEXT("Easings", "Easings"), OutIssues);
}

#undef LOCTEXT_NAMESPACE
