#include "Core/PrismTheme.h"

#include "Core/PrismTextScale.h"
#include "Core/PrismThemeRegistry.h"
#include "Engine/Font.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styles/PrismGradientPreset.h"
#include "Styles/PrismKeyGlyphs.h"
#include "Styles/PrismStyleAsset.h"
#include "Styling/CoreStyle.h"
#include "UObject/Package.h"

namespace PrismThemePrivate
{
	/** A chain of parents longer than this is a loop or a mistake. */
	constexpr int32 MaxParentDepth = 8;

	/** Aliases that lead further than this are a loop or a mistake. */
	constexpr int32 MaxAliasDepth = 8;

	/** Line height of a typical UI font relative to its size. Only used when fonts cannot be measured (no renderer). */
	constexpr float FallbackLineHeightRatio = 1.2f;

	FLinearColor Hex(const TCHAR* HexString, float Alpha = 1.f)
	{
		// FColor is sRGB; the conversion to FLinearColor decodes it, which is what a hex value from Figma needs.
		FLinearColor Color(FColor::FromHex(HexString));
		Color.A = Alpha;
		return Color;
	}

	FPrismTypography MakeTypography(FName Family, FName Typeface, float Size, float LineHeight, float LetterSpacingPercent = 0.f)
	{
		FPrismTypography Style;
		Style.FontFamily = Family;
		Style.Typeface = Typeface;
		Style.Size = Size;
		Style.LineHeightUnit = EPrismLineHeightUnit::Pixels;
		Style.LineHeight = LineHeight;
		Style.LetterSpacingUnit = EPrismLetterSpacingUnit::Percent;
		Style.LetterSpacing = LetterSpacingPercent;
		return Style;
	}

	FPrismShadow MakeShadow(float OffsetY, float Blur, float Opacity)
	{
		return FPrismShadow(EPrismShadowType::Drop, FVector2D(0.0, OffsetY), Blur, 0.f, FPrismColor(FName(TEXT("Shadow")), Opacity));
	}
}

template <typename VisitorType>
bool UPrismTheme::VisitChain(VisitorType&& Visitor) const
{
	const UPrismTheme* Current = this;
	for (int32 Depth = 0; Current && Depth < PrismThemePrivate::MaxParentDepth; ++Depth)
	{
		if (Visitor(*Current))
		{
			return true;
		}
		Current = Current->Parent;
		if (Current == this)
		{
			break;
		}
	}
	return false;
}

template <typename ValueType>
bool UPrismTheme::FindValue(TMap<FName, ValueType> UPrismTheme::* Values, TMap<FName, FName> UPrismTheme::* Aliases, FName Token, ValueType& OutValue) const
{
	for (int32 Depth = 0; Depth <= PrismThemePrivate::MaxAliasDepth && !Token.IsNone(); ++Depth)
	{
		bool bFound = false;
		FName Next;
		VisitChain([&](const UPrismTheme& Theme)
		{
			if (const ValueType* Value = (Theme.*Values).Find(Token))
			{
				OutValue = *Value;
				bFound = true;
				return true;
			}
			if (const FName* Alias = (Theme.*Aliases).Find(Token))
			{
				Next = *Alias;
				return true;
			}
			return false;
		});
		if (bFound)
		{
			return true;
		}
		// From this theme again, not from the one with the alias: a child's own value for the name it leads to has to win.
		Token = Next;
	}
	return false;
}

bool UPrismTheme::FindColor(FName Token, FLinearColor& OutColor) const
{
	return FindValue(&UPrismTheme::Colors, &UPrismTheme::ColorAliases, Token, OutColor);
}

bool UPrismTheme::FindNumber(FName Token, float& OutValue) const
{
	return FindValue(&UPrismTheme::Numbers, &UPrismTheme::NumberAliases, Token, OutValue);
}

FLinearColor UPrismTheme::GetColor(FName Token, FLinearColor Fallback) const
{
	FindColor(Token, Fallback);
	return Fallback;
}

float UPrismTheme::GetNumber(FName Token, float Fallback) const
{
	FindNumber(Token, Fallback);
	return Fallback;
}

const FPrismFontFamily* UPrismTheme::FindFont(FName Token) const
{
	const FPrismFontFamily* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Fonts.Find(Token); return Result != nullptr; });
	return Result;
}

const FPrismTypography* UPrismTheme::FindTypography(FName Token) const
{
	const FPrismTypography* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Typography.Find(Token); return Result != nullptr; });
	return Result;
}

const FPrismShadowPreset* UPrismTheme::FindShadow(FName Token) const
{
	const FPrismShadowPreset* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Shadows.Find(Token); return Result != nullptr; });
	return Result;
}

const TSoftObjectPtr<UPrismGradientPreset>* UPrismTheme::FindGradient(FName Token) const
{
	const TSoftObjectPtr<UPrismGradientPreset>* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Gradients.Find(Token); return Result != nullptr; });
	return Result;
}

const FPrismEasingCurve* UPrismTheme::FindEasing(FName Token) const
{
	const FPrismEasingCurve* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Easings.Find(Token); return Result != nullptr; });
	return Result;
}

const TSoftObjectPtr<UObject>* UPrismTheme::FindIcon(FName Token) const
{
	const TSoftObjectPtr<UObject>* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Icons.Find(Token); return Result != nullptr; });
	return Result;
}

TSoftObjectPtr<UPrismKeyGlyphs> UPrismTheme::FindKeyGlyphs() const
{
	TSoftObjectPtr<UPrismKeyGlyphs> Result;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.KeyGlyphs; return !Result.IsNull(); });
	return Result;
}

const TSoftObjectPtr<USoundBase>* UPrismTheme::FindSound(FName Token) const
{
	const TSoftObjectPtr<USoundBase>* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Sounds.Find(Token); return Result != nullptr; });
	return Result;
}

const TSoftObjectPtr<UPrismStyleAsset>* UPrismTheme::FindStyle(FName Token) const
{
	const TSoftObjectPtr<UPrismStyleAsset>* Result = nullptr;
	VisitChain([&](const UPrismTheme& Theme) { Result = Theme.Styles.Find(Token); return Result != nullptr; });
	return Result;
}

bool UPrismTheme::FontHasTypeface(const UFont* Font, FName Typeface)
{
	if (const FCompositeFont* Composite = Font ? Font->GetCompositeFont() : nullptr)
	{
		for (const FTypefaceEntry& Entry : Composite->DefaultTypeface.Fonts)
		{
			if (Entry.Name == Typeface)
			{
				return true;
			}
		}
	}
	return false;
}

float UPrismTheme::PixelsToFontSize(float Pixels)
{
	// FSlateFontInfo sizes are points at Slate's render DPI: a size of 12 is drawn 16 px tall.
	return Pixels * 72.f / static_cast<float>(FontConstants::RenderDPI);
}

bool UPrismTheme::ResolveTypography(FName Token, FPrismResolvedTypography& OutResolved) const
{
	const FPrismTypography* Style = FindTypography(Token);
	if (!Style)
	{
		return false;
	}

	const float TextScale = PrismTextScale::Get();
	const float FontSize = PixelsToFontSize(Style->Size * TextScale);
	const FPrismFontFamily* Family = FindFont(Style->FontFamily);
	const UFont* FontObject = Family ? Family->Font.Get() : nullptr;
	if (FontObject)
	{
		const FName Typeface = FontHasTypeface(FontObject, Style->Typeface) ? Style->Typeface : Family->DefaultTypeface;
		OutResolved.Font = FSlateFontInfo(FontObject, FontSize, Typeface);
	}
	else
	{
		// Not loaded yet (or not set): the engine's default font keeps text readable until the theme font arrives.
		OutResolved.Font = FCoreStyle::GetDefaultFontStyle(Style->Typeface, FontSize);
	}

	// Slate measures letter spacing in thousandths of the font size, so it grows with the text scale by itself.
	OutResolved.Font.LetterSpacing = Style->LetterSpacingUnit == EPrismLetterSpacingUnit::Percent
		? FMath::RoundToInt32(Style->LetterSpacing * 10.f)
		: FMath::RoundToInt32(Style->LetterSpacing * 1000.f / FMath::Max(Style->Size, 1.f));

	OutResolved.LineHeightPercentage = 1.f;
	OutResolved.HalfLeading = 0.f;
	if (Style->LineHeightUnit != EPrismLineHeightUnit::Auto && Style->LineHeight > 0.f)
	{
		const float TargetPixels = TextScale * (Style->LineHeightUnit == EPrismLineHeightUnit::Pixels ? Style->LineHeight : Style->Size * Style->LineHeight / 100.f);
		float NaturalPixels = 0.f;
		if (FSlateApplication::IsInitialized())
		{
			if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
			{
				NaturalPixels = static_cast<float>(Renderer->GetFontMeasureService()->GetMaxCharacterHeight(OutResolved.Font, 1.f));
			}
		}
		if (NaturalPixels <= 0.f)
		{
			NaturalPixels = Style->Size * TextScale * PrismThemePrivate::FallbackLineHeightRatio;
		}
		OutResolved.LineHeightPercentage = TargetPixels / NaturalPixels;
		OutResolved.HalfLeading = (TargetPixels - NaturalPixels) * 0.5f;
	}

	OutResolved.bHasColor = Style->bHasColor;
	OutResolved.Color = Style->bHasColor ? Style->Color.Resolve(this) : FLinearColor::White;
	OutResolved.Transform = Style->Transform;
	return true;
}

template <typename MapType>
void UPrismTheme::CollectTokens(MapType UPrismTheme::* Map, TArray<FName>& OutTokens) const
{
	VisitChain([&](const UPrismTheme& Theme)
	{
		for (const auto& Pair : Theme.*Map)
		{
			OutTokens.AddUnique(Pair.Key);
		}
		return false;
	});
	OutTokens.Sort([](const FName& A, const FName& B) { return A.LexicalLess(B); });
}

void UPrismTheme::GetColorTokens(TArray<FName>& OutTokens) const
{
	CollectTokens(&UPrismTheme::Colors, OutTokens);
	CollectTokens(&UPrismTheme::ColorAliases, OutTokens);
}

void UPrismTheme::GetNumberTokens(TArray<FName>& OutTokens) const
{
	CollectTokens(&UPrismTheme::Numbers, OutTokens);
	CollectTokens(&UPrismTheme::NumberAliases, OutTokens);
}

TArray<FName> UPrismTheme::GetColorAliasOptions() const
{
	TArray<FName> Tokens;
	GetColorTokens(Tokens);
	return Tokens;
}

TArray<FName> UPrismTheme::GetNumberAliasOptions() const
{
	TArray<FName> Tokens;
	GetNumberTokens(Tokens);
	return Tokens;
}

void UPrismTheme::GetFontTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Fonts, OutTokens); }
void UPrismTheme::GetTypographyTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Typography, OutTokens); }
void UPrismTheme::GetShadowTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Shadows, OutTokens); }
void UPrismTheme::GetGradientTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Gradients, OutTokens); }
void UPrismTheme::GetEasingTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Easings, OutTokens); }
void UPrismTheme::GetIconTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Icons, OutTokens); }
void UPrismTheme::GetSoundTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Sounds, OutTokens); }
void UPrismTheme::GetStyleTokens(TArray<FName>& OutTokens) const { CollectTokens(&UPrismTheme::Styles, OutTokens); }

void UPrismTheme::GatherSoftAssets(TArray<FSoftObjectPath>& OutPaths, bool bOnlyUnloaded) const
{
	const auto Add = [&OutPaths, bOnlyUnloaded](const auto& Asset)
	{
		if (!Asset.IsNull() && (!bOnlyUnloaded || !Asset.IsValid()))
		{
			OutPaths.AddUnique(Asset.ToSoftObjectPath());
		}
	};
	VisitChain([&Add](const UPrismTheme& Theme)
	{
		for (const TPair<FName, FPrismFontFamily>& Pair : Theme.Fonts)
		{
			Add(Pair.Value.Font);
		}
		for (const TPair<FName, TSoftObjectPtr<UPrismGradientPreset>>& Pair : Theme.Gradients)
		{
			Add(Pair.Value);
		}
		for (const TPair<FName, TSoftObjectPtr<UObject>>& Pair : Theme.Icons)
		{
			Add(Pair.Value);
		}
		Add(Theme.KeyGlyphs);
		for (const TPair<FName, TSoftObjectPtr<USoundBase>>& Pair : Theme.Sounds)
		{
			Add(Pair.Value);
		}
		for (const TPair<FName, TSoftObjectPtr<UPrismStyleAsset>>& Pair : Theme.Styles)
		{
			Add(Pair.Value);
		}
		return false;
	});
}

UPrismTheme* UPrismTheme::GetBuiltInTheme()
{
	using namespace PrismThemePrivate;

	static TWeakObjectPtr<UPrismTheme> BuiltIn;
	if (UPrismTheme* Existing = BuiltIn.Get())
	{
		return Existing;
	}

	UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage(), TEXT("PrismBuiltInTheme"), RF_Transient);
	// Rooted: widgets hold it without a strong reference when no theme asset is set.
	Theme->AddToRoot();
	BuiltIn = Theme;

	Theme->DisplayName = NSLOCTEXT("PrismUI", "BuiltInDarkTheme", "Prism Dark");

	TMap<FName, FLinearColor>& C = Theme->Colors;
	C.Add(TEXT("Background"), Hex(TEXT("0F1115")));
	C.Add(TEXT("Surface"), Hex(TEXT("171A21")));
	C.Add(TEXT("Surface.Elevated"), Hex(TEXT("1F232C")));
	C.Add(TEXT("Surface.Hover"), Hex(TEXT("262B36")));
	C.Add(TEXT("Primary"), Hex(TEXT("4C8DFF")));
	C.Add(TEXT("Primary.Hover"), Hex(TEXT("6BA1FF")));
	C.Add(TEXT("Primary.Pressed"), Hex(TEXT("3B76DB")));
	C.Add(TEXT("On.Primary"), Hex(TEXT("FFFFFF")));
	C.Add(TEXT("Secondary"), Hex(TEXT("2A303C")));
	C.Add(TEXT("Secondary.Hover"), Hex(TEXT("343B49")));
	C.Add(TEXT("Secondary.Pressed"), Hex(TEXT("232832")));
	C.Add(TEXT("On.Secondary"), Hex(TEXT("E6E9EF")));
	C.Add(TEXT("Accent"), Hex(TEXT("8B5CF6")));
	C.Add(TEXT("Text.Primary"), Hex(TEXT("F2F4F8")));
	C.Add(TEXT("Text.Secondary"), Hex(TEXT("A9B1C1")));
	C.Add(TEXT("Text.Disabled"), Hex(TEXT("5D6575")));
	C.Add(TEXT("Border"), Hex(TEXT("2E3440")));
	C.Add(TEXT("Border.Strong"), Hex(TEXT("4A5263")));
	C.Add(TEXT("Success"), Hex(TEXT("34C77B")));
	C.Add(TEXT("Warning"), Hex(TEXT("F5A524")));
	C.Add(TEXT("Error"), Hex(TEXT("F0506E")));
	C.Add(TEXT("Info"), Hex(TEXT("3EA6FF")));
	C.Add(TEXT("Focus"), Hex(TEXT("8AB4FF")));
	C.Add(TEXT("Overlay"), Hex(TEXT("000000"), 0.6f));
	C.Add(TEXT("Shadow"), Hex(TEXT("000000")));

	const TSoftObjectPtr<UFont> Roboto(FSoftObjectPath(TEXT("/Engine/EngineFonts/Roboto.Roboto")));
	const TSoftObjectPtr<UFont> Mono(FSoftObjectPath(TEXT("/Engine/EngineFonts/DroidSansMono.DroidSansMono")));
	for (const TCHAR* Family : { TEXT("Primary"), TEXT("Secondary"), TEXT("Display"), TEXT("Fallback") })
	{
		Theme->Fonts.Add(Family).Font = Roboto;
	}
	Theme->Fonts.Add(TEXT("Monospace")).Font = Mono;

	// Test sounds that come with the plugin (Tools/Python/prism_create_sounds.py), so a new project hears its UI.
	for (const TCHAR* Name : { TEXT("Hover"), TEXT("Click"), TEXT("Back"), TEXT("Toggle"), TEXT("Tick"), TEXT("Error"), TEXT("Open"), TEXT("Close"), TEXT("Notify") })
	{
		const FString Path = FString::Printf(TEXT("/PrismUI/Sounds/S_Prism%s.S_Prism%s"), Name, Name);
		Theme->Sounds.Add(FName(FString::Printf(TEXT("Sound.%s"), Name)), TSoftObjectPtr<USoundBase>(FSoftObjectPath(Path)));
	}

	// The style assets that come with the plugin (Tools/Python/prism_create_theme_styles.py). They look as the widgets do
	// without them; what they give is a name another theme can fill with a shape of its own.
	for (const TCHAR* Name : { TEXT("Button.Primary"), TEXT("Button.Secondary"), TEXT("Button.Outline"), TEXT("Button.Ghost"), TEXT("Button.Danger"), TEXT("Button.Tab"),
		TEXT("Select.Default"), TEXT("Section.Default"), TEXT("Dialog.Default"), TEXT("Menu.Default"), TEXT("Carousel.Default"),
		TEXT("NumberBox.Default"), TEXT("Drag.Default") })
	{
		const FString AssetName = TEXT("UI_Prism") + FString(Name).Replace(TEXT("."), TEXT(""));
		Theme->Styles.Add(FName(Name), TSoftObjectPtr<UPrismStyleAsset>(FSoftObjectPath(FString::Printf(TEXT("/PrismUI/Styles/%s.%s"), *AssetName, *AssetName))));
	}

	TMap<FName, FPrismTypography>& T = Theme->Typography;
	T.Add(TEXT("Display.Large"), MakeTypography(TEXT("Display"), TEXT("Bold"), 48.f, 56.f, -1.f));
	T.Add(TEXT("Heading.Large"), MakeTypography(TEXT("Display"), TEXT("Bold"), 32.f, 40.f));
	T.Add(TEXT("Heading.Medium"), MakeTypography(TEXT("Display"), TEXT("Bold"), 24.f, 32.f));
	T.Add(TEXT("Heading.Small"), MakeTypography(TEXT("Display"), TEXT("Bold"), 20.f, 28.f));
	T.Add(TEXT("Body.Large"), MakeTypography(TEXT("Primary"), TEXT("Regular"), 18.f, 28.f));
	T.Add(TEXT("Body.Medium"), MakeTypography(TEXT("Primary"), TEXT("Regular"), 16.f, 24.f));
	T.Add(TEXT("Body.Small"), MakeTypography(TEXT("Primary"), TEXT("Regular"), 14.f, 20.f));
	T.Add(TEXT("Label.Large"), MakeTypography(TEXT("Primary"), TEXT("Bold"), 16.f, 20.f));
	T.Add(TEXT("Label.Medium"), MakeTypography(TEXT("Primary"), TEXT("Bold"), 14.f, 20.f));
	T.Add(TEXT("Label.Small"), MakeTypography(TEXT("Primary"), TEXT("Bold"), 12.f, 16.f, 2.f));
	T.Add(TEXT("Caption"), MakeTypography(TEXT("Primary"), TEXT("Regular"), 12.f, 16.f));
	T.Add(TEXT("Code"), MakeTypography(TEXT("Monospace"), TEXT("Regular"), 14.f, 20.f));

	TMap<FName, float>& N = Theme->Numbers;
	N.Add(TEXT("Spacing.0"), 0.f);
	N.Add(TEXT("Spacing.1"), 4.f);
	N.Add(TEXT("Spacing.2"), 8.f);
	N.Add(TEXT("Spacing.3"), 12.f);
	N.Add(TEXT("Spacing.4"), 16.f);
	N.Add(TEXT("Spacing.5"), 20.f);
	N.Add(TEXT("Spacing.6"), 24.f);
	N.Add(TEXT("Spacing.8"), 32.f);
	N.Add(TEXT("Spacing.10"), 40.f);
	N.Add(TEXT("Spacing.12"), 48.f);
	N.Add(TEXT("Radius.None"), 0.f);
	N.Add(TEXT("Radius.Sm"), 4.f);
	N.Add(TEXT("Radius.Md"), 8.f);
	N.Add(TEXT("Radius.Lg"), 12.f);
	N.Add(TEXT("Radius.Xl"), 16.f);
	N.Add(TEXT("Radius.Full"), 9999.f);
	N.Add(TEXT("Border.Thin"), 1.f);
	N.Add(TEXT("Border.Thick"), 2.f);
	N.Add(TEXT("Opacity.Disabled"), 0.4f);
	N.Add(TEXT("Opacity.Hint"), 0.6f);
	N.Add(TEXT("Icon.Sm"), 16.f);
	N.Add(TEXT("Icon.Md"), 20.f);
	N.Add(TEXT("Icon.Lg"), 24.f);
	N.Add(TEXT("Icon.Xl"), 32.f);
	N.Add(TEXT("Blur.Sm"), 8.f);
	N.Add(TEXT("Blur.Md"), 16.f);
	N.Add(TEXT("Blur.Lg"), 32.f);
	N.Add(TEXT("Duration.Instant"), 0.f);
	N.Add(TEXT("Duration.Fast"), 0.1f);
	N.Add(TEXT("Duration.Normal"), 0.18f);
	N.Add(TEXT("Duration.Slow"), 0.3f);
	N.Add(TEXT("Duration.Hold"), 1.f);
	N.Add(TEXT("Duration.Notification"), 5.f);
	N.Add(TEXT("Control.Height.Sm"), 32.f);
	N.Add(TEXT("Control.Height.Md"), 40.f);
	N.Add(TEXT("Control.Height.Lg"), 48.f);

	FPrismShadowPreset& Small = Theme->Shadows.Add(TEXT("Shadow.Sm"));
	Small.Layers.Add(MakeShadow(1.f, 2.f, 0.3f));
	FPrismShadowPreset& Medium = Theme->Shadows.Add(TEXT("Shadow.Md"));
	Medium.Layers.Add(MakeShadow(4.f, 12.f, 0.35f));
	Medium.Layers.Add(MakeShadow(1.f, 3.f, 0.3f));
	FPrismShadowPreset& Large = Theme->Shadows.Add(TEXT("Shadow.Lg"));
	Large.Layers.Add(MakeShadow(12.f, 32.f, 0.4f));
	Large.Layers.Add(MakeShadow(4.f, 8.f, 0.3f));

	Theme->Easings.Add(TEXT("Easing.Linear"), FPrismEasingCurve(EPrismEasing::Linear));
	Theme->Easings.Add(TEXT("Easing.Standard"), FPrismEasingCurve(EPrismEasing::EaseOutCubic));
	Theme->Easings.Add(TEXT("Easing.Emphasized"), FPrismEasingCurve(EPrismEasing::CubicBezier));
	Theme->Easings.Add(TEXT("Easing.Bounce"), FPrismEasingCurve(EPrismEasing::EaseOutBack));

	return Theme;
}

UPrismTheme* UPrismTheme::GetBuiltInLightTheme()
{
	using namespace PrismThemePrivate;

	static TWeakObjectPtr<UPrismTheme> BuiltIn;
	if (UPrismTheme* Existing = BuiltIn.Get())
	{
		return Existing;
	}

	UPrismTheme* Theme = NewObject<UPrismTheme>(GetTransientPackage(), TEXT("PrismBuiltInLightTheme"), RF_Transient);
	Theme->AddToRoot();
	BuiltIn = Theme;

	// Only colours differ: everything else comes from the dark theme through the parent link.
	Theme->Parent = GetBuiltInTheme();
	Theme->DisplayName = NSLOCTEXT("PrismUI", "BuiltInLightTheme", "Prism Light");

	TMap<FName, FLinearColor>& C = Theme->Colors;
	C.Add(TEXT("Background"), Hex(TEXT("F5F6F8")));
	C.Add(TEXT("Surface"), Hex(TEXT("FFFFFF")));
	C.Add(TEXT("Surface.Elevated"), Hex(TEXT("FFFFFF")));
	C.Add(TEXT("Surface.Hover"), Hex(TEXT("EEF0F4")));
	C.Add(TEXT("Primary"), Hex(TEXT("2563EB")));
	C.Add(TEXT("Primary.Hover"), Hex(TEXT("3B76F0")));
	C.Add(TEXT("Primary.Pressed"), Hex(TEXT("1D4FC2")));
	C.Add(TEXT("On.Primary"), Hex(TEXT("FFFFFF")));
	C.Add(TEXT("Secondary"), Hex(TEXT("E7EAF0")));
	C.Add(TEXT("Secondary.Hover"), Hex(TEXT("DCE0E8")));
	C.Add(TEXT("Secondary.Pressed"), Hex(TEXT("CDD2DC")));
	C.Add(TEXT("On.Secondary"), Hex(TEXT("1A1D23")));
	C.Add(TEXT("Accent"), Hex(TEXT("7C3AED")));
	C.Add(TEXT("Text.Primary"), Hex(TEXT("14171C")));
	C.Add(TEXT("Text.Secondary"), Hex(TEXT("505868")));
	C.Add(TEXT("Text.Disabled"), Hex(TEXT("A0A7B4")));
	C.Add(TEXT("Border"), Hex(TEXT("D5D9E0")));
	C.Add(TEXT("Border.Strong"), Hex(TEXT("AEB5C0")));
	C.Add(TEXT("Success"), Hex(TEXT("1F9D5B")));
	C.Add(TEXT("Warning"), Hex(TEXT("C77E0A")));
	C.Add(TEXT("Error"), Hex(TEXT("D6304F")));
	C.Add(TEXT("Info"), Hex(TEXT("1A7FD6")));
	C.Add(TEXT("Focus"), Hex(TEXT("2563EB")));
	C.Add(TEXT("Overlay"), Hex(TEXT("000000"), 0.4f));
	C.Add(TEXT("Shadow"), Hex(TEXT("1A2233"), 0.5f));

	return Theme;
}

#if WITH_EDITOR
void UPrismTheme::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	// Editing a theme updates every widget that is on screen, in the designer and in a running game alike.
	FPrismThemeRegistry::BroadcastThemeChanged();
}

void UPrismTheme::PostEditChangeChainProperty(FPropertyChangedChainEvent& PropertyChangedEvent)
{
	Super::PostEditChangeChainProperty(PropertyChangedEvent);
	FPrismThemeRegistry::BroadcastThemeChanged();
}
#endif
