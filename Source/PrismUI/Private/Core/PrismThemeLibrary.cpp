#include "Core/PrismThemeLibrary.h"

#include "Components/Widget.h"
#include "Core/PrismMotion.h"
#include "Core/PrismSounds.h"
#include "Core/PrismTextScale.h"
#include "Core/PrismTheme.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismThemeSubsystem.h"
#include "Core/PrismUISettings.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Styles/PrismBuiltInStyles.h"
#include "Styles/PrismCarouselStyle.h"
#include "Styles/PrismDialogStyle.h"
#include "Styles/PrismMenuStyle.h"
#include "Styles/PrismDragStyle.h"
#include "Styles/PrismNumberBoxStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Styles/PrismStyleAsset.h"
#include "Styles/PrismToggleStyle.h"
#include "Styles/PrismTooltipStyle.h"

namespace PrismThemeLibraryPrivate
{
	/**
	 * Tokens offered in dropdowns: those of the project's default theme plus the built-in ones (which the bundled
	 * widget styles use), with None first so a token can be cleared.
	 */
	TArray<FName> BuildOptions(void (UPrismTheme::* Getter)(TArray<FName>&) const)
	{
		TArray<FName> Tokens;
		(FPrismThemeRegistry::GetDefaultTheme()->*Getter)(Tokens);
		(UPrismTheme::GetBuiltInTheme()->*Getter)(Tokens);

		TArray<FName> Unique;
		for (const FName& Token : Tokens)
		{
			Unique.AddUnique(Token);
		}
		Unique.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
		Unique.Insert(NAME_None, 0);
		return Unique;
	}

	/**
	 * The icons of every theme of the project. The built-in themes have none, so a project whose default theme has none
	 * either would see an empty list, and could not choose an icon its other themes have.
	 */
	TArray<FName> BuildIconOptions()
	{
		TArray<FName> Tokens = BuildOptions(&UPrismTheme::GetIconTokens);
		TArray<const UPrismTheme*> Themes;
		for (const TSoftObjectPtr<UPrismTheme>& Theme : GetDefault<UPrismUISettings>()->AvailableThemes)
		{
			Themes.AddUnique(Theme.LoadSynchronous());
		}
#if WITH_EDITOR
		for (const UPrismTheme* Theme : FPrismThemeRegistry::LoadAllThemes())
		{
			Themes.AddUnique(Theme);
		}
#endif
		TArray<FName> Others;
		for (const UPrismTheme* Theme : Themes)
		{
			if (Theme)
			{
				Theme->GetIconTokens(Others);
			}
		}
		for (const FName& Token : Others)
		{
			Tokens.AddUnique(Token);
		}
		// None stays first.
		Algo::Sort(MakeArrayView(Tokens).RightChop(1), [](const FName& A, const FName& B) { return A.LexicalLess(B); });
		return Tokens;
	}

	/** The named styles of one class. Loads them to know: style assets are small, and only the details panel asks. */
	TArray<FName> BuildStyleOptions(const UClass* StyleClass)
	{
		TArray<FName> Names = BuildOptions(&UPrismTheme::GetStyleTokens);
		Names.RemoveAll([StyleClass](FName Name)
		{
			if (Name.IsNone())
			{
				return false;
			}
			const TSoftObjectPtr<UPrismStyleAsset>* Entry = FPrismThemeRegistry::GetDefaultTheme()->FindStyle(Name);
			Entry = Entry ? Entry : UPrismTheme::GetBuiltInTheme()->FindStyle(Name);
			const UPrismStyleAsset* Asset = Entry ? Entry->LoadSynchronous() : nullptr;
			return !Asset || !Asset->IsA(StyleClass);
		});
		return Names;
	}
}

UPrismTheme* UPrismThemeLibrary::GetWidgetTheme(const UWidget* Widget)
{
	return FPrismThemeRegistry::ResolveTheme(Widget);
}

void UPrismThemeLibrary::SetActiveTheme(const UObject* WorldContextObject, UPrismTheme* Theme)
{
	if (UPrismThemeSubsystem* Subsystem = UPrismThemeSubsystem::Get(WorldContextObject))
	{
		Subsystem->SetActiveTheme(Theme);
	}
}

UPrismTheme* UPrismThemeLibrary::GetActiveTheme(const UObject* WorldContextObject)
{
	if (const UPrismThemeSubsystem* Subsystem = UPrismThemeSubsystem::Get(WorldContextObject))
	{
		return Subsystem->GetActiveTheme();
	}
	return FPrismThemeRegistry::GetDefaultTheme();
}

void UPrismThemeLibrary::SetPlayerTheme(ULocalPlayer* Player, UPrismTheme* Theme)
{
	if (!Player)
	{
		return;
	}
	if (const UGameInstance* GameInstance = Player->GetGameInstance())
	{
		if (UPrismThemeSubsystem* Subsystem = GameInstance->GetSubsystem<UPrismThemeSubsystem>())
		{
			Subsystem->SetPlayerTheme(Player, Theme);
		}
	}
}

UPrismTheme* UPrismThemeLibrary::GetBuiltInTheme(bool bLight)
{
	return bLight ? UPrismTheme::GetBuiltInLightTheme() : UPrismTheme::GetBuiltInTheme();
}

FLinearColor UPrismThemeLibrary::ResolveColor(const UWidget* Widget, const FPrismColor& Color)
{
	return Color.Resolve(FPrismThemeRegistry::ResolveTheme(Widget));
}

FLinearColor UPrismThemeLibrary::GetThemeColor(const UWidget* Widget, FName Token, FLinearColor Fallback)
{
	return FPrismThemeRegistry::ResolveTheme(Widget)->GetColor(Token, Fallback);
}

float UPrismThemeLibrary::GetThemeNumber(const UWidget* Widget, FName Token, float Fallback)
{
	return FPrismThemeRegistry::ResolveTheme(Widget)->GetNumber(Token, Fallback);
}

FLinearColor UPrismThemeLibrary::ColorFromHex(const FString& Hex)
{
	return FLinearColor(FColor::FromHex(Hex));
}

FString UPrismThemeLibrary::ColorToHex(FLinearColor Color)
{
	return FString::Printf(TEXT("#%s"), *Color.ToFColorSRGB().ToHex());
}

TArray<FName> UPrismThemeLibrary::GetColorTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetColorTokens);
}

TArray<FName> UPrismThemeLibrary::GetNumberTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetNumberTokens);
}

TArray<FName> UPrismThemeLibrary::GetFontTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetFontTokens);
}

TArray<FName> UPrismThemeLibrary::GetTypographyTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetTypographyTokens);
}

TArray<FName> UPrismThemeLibrary::GetShadowTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetShadowTokens);
}

TArray<FName> UPrismThemeLibrary::GetGradientTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetGradientTokens);
}

TArray<FName> UPrismThemeLibrary::GetEasingTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetEasingTokens);
}

TArray<FName> UPrismThemeLibrary::GetIconTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildIconOptions();
}

TArray<FName> UPrismThemeLibrary::GetSoundTokenOptions()
{
	return PrismThemeLibraryPrivate::BuildOptions(&UPrismTheme::GetSoundTokens);
}

TArray<FName> UPrismThemeLibrary::GetButtonStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismButtonStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetToggleStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismToggleStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetTooltipStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismTooltipStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetSelectStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismSelectStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetSectionStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismSectionStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetDialogStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismDialogStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetMenuStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismMenuStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetCarouselStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismCarouselStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetNumberBoxStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismNumberBoxStyle::StaticClass());
}

TArray<FName> UPrismThemeLibrary::GetDragStyleOptions()
{
	return PrismThemeLibraryPrivate::BuildStyleOptions(UPrismDragStyle::StaticClass());
}

FPrismInteractiveLook UPrismThemeLibrary::GetBuiltInButtonLook(EPrismButtonVariant Variant)
{
	return PrismBuiltInStyles::GetButtonLook(Variant);
}

void UPrismThemeLibrary::SetReducedMotion(bool bReduced)
{
	PrismMotion::SetReduced(bReduced);
}

bool UPrismThemeLibrary::IsMotionReduced()
{
	return PrismMotion::IsReduced();
}

void UPrismThemeLibrary::SetTextScale(float Scale)
{
	PrismTextScale::Set(Scale);
}

float UPrismThemeLibrary::GetTextScale()
{
	return PrismTextScale::Get();
}

void UPrismThemeLibrary::PlayThemeSound(const UWidget* Widget, FName Token)
{
	if (Widget)
	{
		PrismSounds::Play(*Widget, Token);
	}
}
