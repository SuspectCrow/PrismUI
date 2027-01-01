#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismSelectStyle.generated.h"

class UPrismScrollStyle;
class UPrismTooltipStyle;
class UPrismTooltipWidget;

/**
 * The design of a Prism Select: the header (the field that is always visible), the dropdown's panel and its rows.
 * The header's arrow (without an Arrow Icon) and the rows' check marks are Prism Indicators with looks of their own.
 */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSelectLook
{
	GENERATED_BODY()

	FPrismSelectLook();

	/** The header and what hover, press, focus and disabled change about it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header")
	FPrismInteractiveLook Header;

	/** Space between the header's edge and its text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header")
	FMargin HeaderPadding = FMargin(16.f, 0.f);

	/** A theme number token for each side of Header Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header")
	FPrismSideTokens HeaderPaddingTokens;

	/** The header is at least this tall. Usually a Control.Height.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header")
	FPrismScalar HeaderMinHeight = FPrismScalar(FName(TEXT("Control.Height.Md")), 40.f);

	/** Text style of the header. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName HeaderTypography = TEXT("Body.Medium");

	/** Colour of the placeholder, shown while nothing is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header")
	FPrismColor PlaceholderColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** An icon of the theme in place of the built-in arrow, drawn pointing down, in the header text's colour. None: the arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName ArrowIcon;

	/** Height of the Arrow Icon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header", meta = (EditCondition = "ArrowIcon != 'None'"))
	FPrismScalar ArrowIconSize = FPrismScalar(FName(TEXT("Icon.Sm")), 16.f);

	/** The Arrow Icon turns upside down while the dropdown is open, with the header's Transition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Header", meta = (EditCondition = "ArrowIcon != 'None'"))
	bool bTurnArrowIcon = true;

	/** The dropdown's panel: fills, corners, border and shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dropdown")
	FPrismShapeAppearance Panel;

	/** Space between the panel's edge and its rows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dropdown")
	FMargin PanelPadding = FMargin(4.f);

	/** A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dropdown")
	FPrismSideTokens PanelPaddingTokens;

	/** Space between the search field and the list. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dropdown", meta = (ClampMin = "0"))
	float SearchSpacing = 4.f;

	/** The dropdown's scroll bar, beside the rows while they do not all fit. Empty uses a Prism Scroll Style's defaults. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dropdown")
	TObjectPtr<UPrismScrollStyle> ScrollStyle;

	/** A row and what the highlight (Hovered), being chosen (Selected) and disabled change about it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismInteractiveLook Entry;

	/** Space inside a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FMargin EntryPadding = FMargin(12.f, 0.f);

	/** A theme number token for each side of Entry Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismSideTokens EntryPaddingTokens;

	/** Text style of a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName EntryTypography = TEXT("Body.Medium");

	/** Space between a row's text and its check mark, and between the header's text and its arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows", meta = (ClampMin = "0"))
	float MarkSpacing = 8.f;

	/** An option's tooltip with a layout of its own. Empty: the built-in Prism Tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips")
	TSubclassOf<UPrismTooltipWidget> TooltipClass;

	/** The design of an option's tooltip: colours, texts, sizes, an arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips")
	TObjectPtr<UPrismTooltipStyle> TooltipStyle;

	/** A tooltip design the theme has by this name. None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips", meta = (EditCondition = "TooltipStyle == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetTooltipStyleOptions"))
	FName TooltipStyleName;

	/** Whether the tooltip starts where the row starts, is centred on it, or ends where it ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips")
	EPrismTooltipAlignment TooltipAlignment = EPrismTooltipAlignment::Center;

	/**
	 * The side of the dropdown an option's tooltip appears on, level with its row. It never covers the dropdown, which is
	 * drawn over it, so Cursor counts as Right.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips")
	EPrismTooltipPlacement TooltipPlacement = EPrismTooltipPlacement::Right;

	/** Space between the dropdown and the tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips", meta = (ClampMin = "0"))
	float TooltipOffset = 8.f;

	/** Seconds the highlight has to stay on a row before its tooltip appears. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Option Tooltips", meta = (ClampMin = "0"))
	float TooltipDelay = 0.3f;

	/** The dropdown opens. None is silent, as for each of these. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName OpenSound = TEXT("Sound.Open");

	/** The dropdown closes with nothing chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName CloseSound = TEXT("Sound.Close");

	/** The highlight moves to another row, by keys or the pointer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName HighlightSound = TEXT("Sound.Hover");

	/** A row is chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName ChooseSound = TEXT("Sound.Click");
};

/** A shared design for Prism Selects: assign it to many and edit it once. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismSelectStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismSelectLook Look;
};
