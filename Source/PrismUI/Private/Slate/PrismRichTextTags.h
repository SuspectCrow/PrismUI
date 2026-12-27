#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateTypes.h"

class ISlateStyle;
class ITextDecorator;
class UPrismRichText;
class UPrismTheme;

/** How a Prism Rich Text turns a tag into a text style. */
namespace PrismRichTextTags
{
	/** A tag's style, and every name in it that was not found (each one a log-ready problem). */
	struct FResolvedTag
	{
		FTextBlockStyle Style;
		ETextTransformPolicy Transform = ETextTransformPolicy::None;
		TArray<FString> Problems;
	};

	/**
	 * The style of a run tagged Name. The tag is looked up as a theme text style, then as a row of the Text Style Set
	 * (StyleSet), then as a shortcut: b and i (Default with its Bold or Italic typeface), c (Default). Its color attribute
	 * is a theme colour token or a hex colour (ResolveColor). What is not found keeps Default's value and adds a problem.
	 */
	FResolvedTag Resolve(const UPrismTheme& Theme, const ISlateStyle* StyleSet, const FTextBlockStyle& Default, const FString& Name,
		const TMap<FString, FString>& Attributes);

	/**
	 * A color attribute's value: a theme colour token (Error) or an sRGB hex colour as Figma shows it (#RGB, #RRGGBB,
	 * #RRGGBBAA). False, with OutProblem, for anything else.
	 */
	bool ResolveColor(const UPrismTheme& Theme, const FString& Value, FLinearColor& OutColor, FString& OutProblem);

	/** Whether the font has a typeface of that name. True when it cannot tell (no composite font yet). */
	bool HasTypeface(const FSlateFontInfo& Font, FName Typeface);

	/**
	 * The decorator that styles every tag no decorator before it took: it goes last, after the engine's, CommonUI's
	 * (<text>, <input>) and Prism's links.
	 */
	TSharedRef<ITextDecorator> MakeStyleDecorator(const UPrismRichText& Owner);

	/** The decorator of links: <a id="help">Help</> becomes a Prism link widget that tells Owner its id when clicked. */
	TSharedRef<ITextDecorator> MakeLinkDecorator(UPrismRichText& Owner);

	/** Side of the checkerboard drawn for an icon the theme does not have, in pixels at 100% scale. */
	constexpr float MissingIconSize = 24.f;

	/** What an <icon> tag draws. */
	struct FResolvedIcon
	{
		/** The texture or material. Null while it is still loading (the space stays empty) or when Missing. */
		UObject* Resource = nullptr;
		/**
		 * Draw the checkerboard: no id, an id the theme lacks, an empty entry, or an asset that is neither a texture nor
		 * a User Interface material.
		 */
		bool bMissing = false;
		FVector2f Size = FVector2f(MissingIconSize, MissingIconSize);
		/** Multiplies the icon's colours; white (no color attribute) keeps them. */
		FLinearColor Tint = FLinearColor::White;
		TArray<FString> Problems;
	};

	/**
	 * Resolves <icon id="Coin" size="24.5" color="Error"/> on a line of Font. id is an icon of the theme. size is the
	 * height in pixels, a number or a number token (Icon.Lg); without it the icon is as tall as Font's size. The width
	 * follows a texture's aspect; a User Interface material, or an icon still loading, is square. color, a theme
	 * colour token or a hex colour (ResolveColor), is a tint. Every mistake adds a problem.
	 */
	FResolvedIcon ResolveIcon(const UPrismTheme& Theme, const FSlateFontInfo& Font, const TMap<FString, FString>& Attributes);

	/** The run baseline that centres an icon Height tall on a text line of Font (unscaled, as FSlateWidgetRun takes it). */
	int16 GetIconBaseline(const FSlateFontInfo& Font, float Height);

	/** The decorator of icons: <icon id="Coin"/> becomes the theme's icon, inline in the text. */
	TSharedRef<ITextDecorator> MakeIconDecorator(const UPrismRichText& Owner);
}
