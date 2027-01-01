#include "Tokens/PrismTokenKind.h"

#include "Components/Widget.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeLibrary.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Font.h"
#include "Sound/SoundBase.h"
#include "Styles/PrismCarouselStyle.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismMenuStyle.h"
#include "Styles/PrismDragStyle.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismToggleStyle.h"
#include "Styles/PrismTooltipStyle.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "PrismTokenKind"

namespace PrismTokenKindPrivate
{
	/** Parents and aliases that lead further than this are a loop or a mistake. */
	constexpr int32 MaxParentDepth = 32;

	const TCHAR* const LibraryPrefix = TEXT("PrismUI.PrismThemeLibrary.");

	FText NumberText(float Value)
	{
		static const FNumberFormattingOptions Format = FNumberFormattingOptions().SetUseGrouping(false).SetMaximumFractionalDigits(3);
		return FText::AsNumber(Value, &Format);
	}

	template <typename AssetType>
	FText AssetText(const TSoftObjectPtr<AssetType>* Asset)
	{
		return Asset && !Asset->IsNull() ? FText::FromString(Asset->GetAssetName()) : LOCTEXT("NoAsset", "no asset");
	}

	/** The token an alias leads to, or None for a token with a value of its own. The nearest theme that has either wins. */
	template <typename ValueType>
	FName FindAlias(const UPrismTheme& Theme, TMap<FName, ValueType> UPrismTheme::* Values, TMap<FName, FName> UPrismTheme::* Aliases, FName Token)
	{
		const UPrismTheme* Current = &Theme;
		for (int32 Depth = 0; Current && Depth < MaxParentDepth; ++Depth, Current = Current->Parent)
		{
			if ((Current->*Values).Contains(Token))
			{
				return NAME_None;
			}
			if (const FName* Alias = (Current->*Aliases).Find(Token))
			{
				return *Alias;
			}
		}
		return NAME_None;
	}

	void DescribeColor(const UPrismTheme& Theme, FName Token, FPrismTokenPreview& Out)
	{
		FLinearColor Color;
		Theme.FindColor(Token, Color);
		Out.Color = Color;
		Out.Text = FText::FromString(PrismTokens::ToHex(Color));
		Out.AliasOf = FindAlias(Theme, &UPrismTheme::Colors, &UPrismTheme::ColorAliases, Token);
	}

	void DescribeNumber(const UPrismTheme& Theme, FName Token, FPrismTokenPreview& Out)
	{
		float Number = 0.f;
		Theme.FindNumber(Token, Number);
		Out.Number = Number;
		Out.Text = NumberText(Number);
		Out.AliasOf = FindAlias(Theme, &UPrismTheme::Numbers, &UPrismTheme::NumberAliases, Token);
	}

	/** Size, line height and weight, as Figma writes a text style: 16 / 24 Regular. */
	void DescribeTypography(const UPrismTheme& Theme, FName Token, FPrismTokenPreview& Out)
	{
		const FPrismTypography& Style = *Theme.FindTypography(Token);
		const FText Typeface = FText::FromName(Style.Typeface);
		if (Style.LineHeightUnit == EPrismLineHeightUnit::Auto)
		{
			Out.Text = FText::Format(LOCTEXT("TypographyAuto", "{0} {1}"), NumberText(Style.Size), Typeface);
			return;
		}
		const FText LineHeight = Style.LineHeightUnit == EPrismLineHeightUnit::Percent
			? FText::Format(LOCTEXT("Percent", "{0}%"), NumberText(Style.LineHeight)) : NumberText(Style.LineHeight);
		Out.Text = FText::Format(LOCTEXT("Typography", "{0} / {1} {2}"), NumberText(Style.Size), LineHeight, Typeface);
	}

	void DescribeSound(const UPrismTheme& Theme, FName Token, FPrismTokenPreview& Out)
	{
		const TSoftObjectPtr<USoundBase>* Sound = Theme.FindSound(Token);
		Out.Text = AssetText(Sound);
		Out.Sound = *Sound;
	}

	void DescribeStyle(const UPrismTheme& Theme, FName Token, FPrismTokenPreview& Out)
	{
		Out.Text = AssetText(Theme.FindStyle(Token));
	}

	template <typename StyleType>
	bool HasStyle(const UPrismTheme& Theme, FName Name)
	{
		const TSoftObjectPtr<UPrismStyleAsset>* Entry = Theme.FindStyle(Name);
		// An empty entry or a lost asset is the theme's own problem.
		const UPrismStyleAsset* Asset = Entry ? Entry->LoadSynchronous() : nullptr;
		return Entry && (!Asset || Asset->IsA<StyleType>());
	}

	const TArray<FPrismTokenKind>& GetKinds()
	{
		using FLibrary = UPrismThemeLibrary;
		static const TArray<FPrismTokenKind> Kinds = {
			{ TEXT("GetColorTokenOptions"), &FLibrary::GetColorTokenOptions, LOCTEXT("ColorKind", "colour"),
				[](const UPrismTheme& Theme, FName Name) { FLinearColor Unused; return Theme.FindColor(Name, Unused); }, &DescribeColor },
			{ TEXT("GetNumberTokenOptions"), &FLibrary::GetNumberTokenOptions, LOCTEXT("NumberKind", "number"),
				[](const UPrismTheme& Theme, FName Name) { float Unused; return Theme.FindNumber(Name, Unused); }, &DescribeNumber },
			{ TEXT("GetFontTokenOptions"), &FLibrary::GetFontTokenOptions, LOCTEXT("FontKind", "font"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindFont(Name) != nullptr; },
				[](const UPrismTheme& Theme, FName Name, FPrismTokenPreview& Out) { Out.Text = AssetText(&Theme.FindFont(Name)->Font); } },
			{ TEXT("GetTypographyTokenOptions"), &FLibrary::GetTypographyTokenOptions, LOCTEXT("TypographyKind", "text style"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindTypography(Name) != nullptr; }, &DescribeTypography },
			{ TEXT("GetShadowTokenOptions"), &FLibrary::GetShadowTokenOptions, LOCTEXT("ShadowKind", "shadow"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindShadow(Name) != nullptr; },
				[](const UPrismTheme& Theme, FName Name, FPrismTokenPreview& Out)
				{
					Out.Text = FText::Format(LOCTEXT("ShadowLayers", "{0} {0}|plural(one=layer,other=layers)"), Theme.FindShadow(Name)->Layers.Num());
				} },
			{ TEXT("GetGradientTokenOptions"), &FLibrary::GetGradientTokenOptions, LOCTEXT("GradientKind", "gradient"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindGradient(Name) != nullptr; },
				[](const UPrismTheme& Theme, FName Name, FPrismTokenPreview& Out) { Out.Text = AssetText(Theme.FindGradient(Name)); } },
			{ TEXT("GetEasingTokenOptions"), &FLibrary::GetEasingTokenOptions, LOCTEXT("EasingKind", "easing"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindEasing(Name) != nullptr; },
				[](const UPrismTheme& Theme, FName Name, FPrismTokenPreview& Out) { Out.Text = UEnum::GetDisplayValueAsText(Theme.FindEasing(Name)->Type); } },
			{ TEXT("GetIconTokenOptions"), &FLibrary::GetIconTokenOptions, LOCTEXT("IconKind", "icon"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindIcon(Name) != nullptr; },
				[](const UPrismTheme& Theme, FName Name, FPrismTokenPreview& Out) { Out.Text = AssetText(Theme.FindIcon(Name)); } },
			{ TEXT("GetSoundTokenOptions"), &FLibrary::GetSoundTokenOptions, LOCTEXT("SoundKind", "sound"),
				[](const UPrismTheme& Theme, FName Name) { return Theme.FindSound(Name) != nullptr; }, &DescribeSound },
			{ TEXT("GetButtonStyleOptions"), &FLibrary::GetButtonStyleOptions, LOCTEXT("ButtonStyleKind", "button style"),
				&HasStyle<UPrismButtonStyle>, &DescribeStyle, false },
			{ TEXT("GetSelectStyleOptions"), &FLibrary::GetSelectStyleOptions, LOCTEXT("SelectStyleKind", "select style"),
				&HasStyle<UPrismSelectStyle>, &DescribeStyle, false },
			{ TEXT("GetSectionStyleOptions"), &FLibrary::GetSectionStyleOptions, LOCTEXT("SectionStyleKind", "section style"),
				&HasStyle<UPrismSectionStyle>, &DescribeStyle, false },
			{ TEXT("GetToggleStyleOptions"), &FLibrary::GetToggleStyleOptions, LOCTEXT("ToggleStyleKind", "check box, switch or radio button style"),
				&HasStyle<UPrismToggleStyle>, &DescribeStyle, false },
			{ TEXT("GetTooltipStyleOptions"), &FLibrary::GetTooltipStyleOptions, LOCTEXT("TooltipStyleKind", "tooltip style"),
				&HasStyle<UPrismTooltipStyle>, &DescribeStyle, false },
			{ TEXT("GetDialogStyleOptions"), &FLibrary::GetDialogStyleOptions, LOCTEXT("DialogStyleKind", "dialog style"),
				&HasStyle<UPrismDialogStyle>, &DescribeStyle, false },
			{ TEXT("GetMenuStyleOptions"), &FLibrary::GetMenuStyleOptions, LOCTEXT("MenuStyleKind", "menu style"),
				&HasStyle<UPrismMenuStyle>, &DescribeStyle, false },
			{ TEXT("GetCarouselStyleOptions"), &FLibrary::GetCarouselStyleOptions, LOCTEXT("CarouselStyleKind", "carousel style"),
				&HasStyle<UPrismCarouselStyle>, &DescribeStyle, false },
			{ TEXT("GetNumberBoxStyleOptions"), &FLibrary::GetNumberBoxStyleOptions, LOCTEXT("NumberBoxStyleKind", "number box style"),
				&HasStyle<UPrismNumberBoxStyle>, &DescribeStyle, false },
			{ TEXT("GetDragStyleOptions"), &FLibrary::GetDragStyleOptions, LOCTEXT("DragStyleKind", "drag style"),
				&HasStyle<UPrismDragStyle>, &DescribeStyle, false },
		};
		return Kinds;
	}
}

const FPrismTokenKind* PrismTokens::FindKind(const FProperty& Property)
{
	using namespace PrismTokenKindPrivate;
	static const FName OptionsName(TEXT("GetOptions"));
	const FString& Options = Property.GetMetaData(OptionsName);
	// Asked for every name field of every Details panel in the editor: leaves before any search for one that is not ours.
	if (!Options.StartsWith(LibraryPrefix))
	{
		return nullptr;
	}
	const TCHAR* const Function = *Options + FCString::Strlen(LibraryPrefix);
	return FindKind(Function);
}

const FPrismTokenKind* PrismTokens::FindKind(const TCHAR* Options)
{
	return PrismTokenKindPrivate::GetKinds().FindByPredicate([Options](const FPrismTokenKind& Kind) { return FCString::Stricmp(Options, Kind.Options) == 0; });
}

FPrismTokenKind PrismTokens::MakeStyleKind()
{
	return { TEXT(""), []()
		{
			TArray<FName> Names;
			FPrismThemeRegistry::GetDefaultTheme()->GetStyleTokens(Names);
			return Names;
		}, LOCTEXT("StyleKind", "style"),
		[](const UPrismTheme& Theme, FName Name) { return Theme.FindStyle(Name) != nullptr; }, &PrismTokenKindPrivate::DescribeStyle };
}

TArray<PrismTokens::FGroup> PrismTokens::GroupByName(const TArray<FName>& Tokens, TArray<FName>& Alone)
{
	TArray<FGroup> Groups;
	TMap<FString, int32> Places;
	for (const FName Token : Tokens)
	{
		FString Name = Token.ToString();
		int32 Dot = INDEX_NONE;
		if (Name.FindChar(TEXT('.'), Dot))
		{
			Name.LeftInline(Dot);
		}
		const int32* Known = Places.Find(Name);
		const int32 Place = Known ? *Known : Places.Add(Name, Groups.Add({ Name }));
		Groups[Place].Tokens.Add(Token);
	}
	for (const FGroup& Group : Groups)
	{
		if (Group.Tokens.Num() == 1)
		{
			Alone.Add(Group.Tokens[0]);
		}
	}
	Groups.RemoveAll([](const FGroup& Group) { return Group.Tokens.Num() == 1; });
	return Groups;
}

bool PrismTokens::MatchesWords(FName Token, const TArray<FString>& Words)
{
	const FString Name = Token.ToString();
	for (const FString& Word : Words)
	{
		if (!Name.Contains(Word))
		{
			return false;
		}
	}
	return true;
}

FPrismTokenPreview PrismTokens::Describe(const FPrismTokenKind& Kind, const UPrismTheme& Theme, FName Token)
{
	FPrismTokenPreview Preview;
	Preview.bFound = !Token.IsNone() && Kind.Has(Theme, Token);
	if (Preview.bFound)
	{
		Kind.Describe(Theme, Token, Preview);
	}
	return Preview;
}

const UPrismTheme& PrismTokens::FindThemeFor(const UObject* Object)
{
	for (const UObject* Current = Object; Current; Current = Current->GetOuter())
	{
		if (const UPrismTheme* Theme = Cast<UPrismTheme>(Current))
		{
			return *Theme;
		}
		if (const UWidget* Widget = Cast<UWidget>(Current))
		{
			return *FPrismThemeRegistry::ResolveTheme(Widget);
		}
	}
	return *FPrismThemeRegistry::GetDefaultTheme();
}

FString PrismTokens::ToHex(const FLinearColor& Color)
{
	const FColor Rounded = Color.ToFColorSRGB();
	const FString Hex = Rounded.ToHex();
	return Rounded.A == MAX_uint8 ? Hex.Left(6) : Hex;
}

TOptional<FLinearColor> PrismTokens::FromHex(const FString& Text)
{
	FString Hex = Text.TrimStartAndEnd();
	Hex.RemoveFromStart(TEXT("#"));
	const bool bLength = Hex.Len() == 3 || Hex.Len() == 6 || Hex.Len() == 8;
	for (const TCHAR Digit : Hex)
	{
		if (!FChar::IsHexDigit(Digit))
		{
			return {};
		}
	}
	return bLength ? FLinearColor(FColor::FromHex(Hex)) : TOptional<FLinearColor>();
}

#undef LOCTEXT_NAMESPACE
