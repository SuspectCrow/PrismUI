#pragma once

#include "CoreMinimal.h"
#include "CommonRichTextBlock.h"
#include "Core/PrismEnums.h"
#include "Core/PrismThemeRegistry.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismTextStyle.h"
#include "PrismRichText.generated.h"

class UPrismTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismRichTextLinkClicked, FName, LinkId);

/**
 * Rich text styled by the theme. Every text style of the theme is a tag of its own, with no Data Table to keep:
 * <Heading.Small>Title</>, and any tag takes a colour token: <Body.Medium color="Error">-25</>. Shortcuts: <b>bold</>,
 * <i>italic</> (the default style's Bold and Italic typefaces) and <c color="Primary">colour only</>. Untagged text
 * takes the Typography token and colour, as a Prism Text does. Switch the theme and every tag follows.
 *
 * It is CommonUI's Rich Text underneath: <input action="..."/> icons, <text ...>, scrolling and the engine's
 * decorators (images) work as there. A Text Style Set still adds its rows as tags; a theme text style of the same name
 * wins. Tags do not nest (the engine's markup has no nesting), and a tag always closes with </>.
 *
 * <a id="help">Help</> is a link: the mouse, the keyboard and the gamepad (navigation, then accept) click it, and
 * On Link Clicked gets its id. A link is a widget in the text, so it does not break across lines.
 *
 * <icon id="Coin"/> draws an icon of the theme (its Icons list), centred on the line and as tall as the untagged text's
 * size, keeping its own colours. size="24.5" or size="Icon.Lg" sets its height in pixels, color="Error" tints it. An
 * icon the theme does not have is drawn as a grey 24x24 checkerboard and logged.
 */
UCLASS(meta = (DisplayName = "Prism Rich Text"))
class PRISMUI_API UPrismRichText : public UCommonRichTextBlock, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/** The engine keeps the getter from other classes, though not the setter. */
	using URichTextBlock::GetMinDesiredWidth;

	UPrismRichText(const FObjectInitializer& ObjectInitializer);

	/** A link was clicked: its id attribute (<a id="help">). */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Rich Text")
	FPrismRichTextLinkClicked OnLinkClicked;

	/** Sets how links look in each state. Links already shown take it when the text is laid out again (SetText, a theme change). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Rich Text")
	void SetLinkLook(const FPrismInteractiveLook& InLook);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Rich Text")
	const FPrismInteractiveLook& GetLinkLook() const { return LinkLook; }

	bool GetUnderlineLinks() const { return bUnderlineLinks; }

	/** Called by a link of this text when it is clicked. */
	void HandleLinkClicked(FName LinkId);

	/** Switches the style of untagged text (a Typography token of the theme). A Text Style asset, when set, takes precedence. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Rich Text")
	void SetTypography(FName InTypography);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Rich Text")
	FName GetTypography() const { return Typography; }

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Rich Text")
	void SetColorMode(EPrismTextColorMode InColorMode);

	/** Sets a colour of its own for untagged text (and switches the colour mode to Custom). */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Rich Text")
	void SetTextColor(const FPrismColor& InColor);

	/** (Not SetStyle: CommonUI has one for its own style class.) Uses a Text Style asset's text style and colour instead of this widget's own (not its effects). Null goes back to its own. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Rich Text")
	void SetTextStyle(UPrismTextStyle* InStyle);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Rich Text")
	UPrismTextStyle* GetTextStyle() const { return Style; }

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/**
	 * True when a text style of the theme sets the untagged text's style: its Typography token (the Style's, when one is
	 * set) resolves in the theme this widget uses. The engine's default style settings are not used then.
	 */
	bool IsTypographyActive() const;

	/** The style of untagged text, resolved with the current theme. For tests and tools. */
	const FTextBlockStyle& GetPrismDefaultStyle() const { return PrismDefaultStyle; }

	/** Writes one warning per problem (an unknown tag, colour or typeface) for this widget, not one per layout pass. */
	void ReportMarkupProblem(const FString& Problem) const;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual UPrismTheme* GetThemeOverride() const override { return ThemeOverride; }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ URichTextBlock
	virtual void CreateDecorators(TArray<TSharedRef<ITextDecorator>>& OutDecorators) override;
	virtual void OnMarginChanged(const FMargin& InMargin) override;
	virtual void OnApplyLineHeightToBottomLineChanged(bool InApplyLineHeightToBottomLine) override;

	/** Puts the widget's Margin on the Slate text, moved down by HalfLeading: the letters move, the text's size stays. */
	void SyncMargin();

	/** Resolves the untagged style with the current theme, applies it, and lays the tags out again. */
	void ApplyTheme();

	FName GetEffectiveTypography() const { return Style ? Style->Typography : Typography; }
	EPrismTextColorMode GetEffectiveColorMode() const { return Style ? Style->ColorMode : ColorMode; }
	const FPrismColor& GetEffectiveTextColor() const { return Style ? Style->TextColor : TextColor; }

	/** A shared design: its text style and colour are used instead of the settings below (its effects are not). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	TObjectPtr<UPrismTextStyle> Style;

	/** Text style of the theme for untagged text. None leaves the widget's own default style as it is. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName Typography = TEXT("Body.Medium");

	/** Colour of untagged text. Gradient is not drawn on rich text: it takes the theme colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr"))
	EPrismTextColorMode ColorMode = EPrismTextColorMode::Theme;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (EditCondition = "Style == nullptr && ColorMode == EPrismTextColorMode::Custom", EditConditionHides))
	FPrismColor TextColor = FPrismColor(FName(TEXT("Text.Primary")));

	/** How links (<a id="...">) look: their text colour per state comes from the look's content colours, on its shape. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Links")
	FPrismInteractiveLook LinkLook;

	/** Draws a line under links, in their colour. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Links")
	bool bUnderlineLinks = true;

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", AdvancedDisplay)
	TObjectPtr<UPrismTheme> ThemeOverride;

private:
	/** The untagged style last resolved; tags start from it. */
	FTextBlockStyle PrismDefaultStyle;

	/** The widget's own default style settings, kept while a typography replaces them, so None gives them back. */
	bool bSavedOverrideDefaultStyle = false;
	FTextBlockStyle SavedDefaultTextStyleOverride;
	bool bAppliedPrismDefault = false;

	/** What the active text style asks a line to move down (FPrismResolvedTypography::HalfLeading), 0 without one. */
	float HalfLeading = 0.f;

	mutable TSet<FString> ReportedProblems;

	FPrismThemeBinding ThemeBinding;
};
