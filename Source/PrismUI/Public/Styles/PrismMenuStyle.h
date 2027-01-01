#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismLook.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismMenuStyle.generated.h"

class UPrismKeyHintStyle;
class UPrismTooltipStyle;

/** The design of a Prism Menu and of the submenus it opens: the panel, its rows, headings and separators. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismMenuLook
{
	GENERATED_BODY()

	FPrismMenuLook();

	/** The menu's panel: fills, corners, border and shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FPrismShapeAppearance Panel;

	/** Space between the panel's edge and its rows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FMargin PanelPadding = FMargin(4.f);

	/** A theme number token for each side of Panel Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel")
	FPrismSideTokens PanelPaddingTokens;

	/** The menu is at least this wide. Longer texts make it wider. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Panel", meta = (ClampMin = "0"))
	float MinWidth = 200.f;

	/**
	 * A row and what its states change: Hovered is the highlight, which the pointer, the keys and the gamepad all move;
	 * Selected a check row that is on; Disabled a row that cannot be chosen. Focused is the highlight on such a row, as a
	 * disabled look takes no hover.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismInteractiveLook Row;

	/** Colour of the text and icon of a dangerous row, such as Delete. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismColor DangerColor = FPrismColor(FName(TEXT("Error")));

	/** Space inside a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FMargin RowPadding = FMargin(10.f, 0.f);

	/** A theme number token for each side of Row Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismSideTokens RowPaddingTokens;

	/** A row is at least this tall. Usually a Control.Height.* token. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismScalar RowMinHeight = FPrismScalar(FName(TEXT("Control.Height.Md")), 40.f);

	/** Text style of a row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName RowTypography = TEXT("Body.Medium");

	/** Height of a row's icon, and the width kept for it in every row of a menu that has an icon or a check mark. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	FPrismScalar IconSize = FPrismScalar(FName(TEXT("Icon.Md")), 20.f);

	/** Space between a row's icon and its text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows", meta = (ClampMin = "0"))
	float IconSpacing = 10.f;

	/** The least space between a row's text and its key or submenu arrow. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows", meta = (ClampMin = "0"))
	float KeySpacing = 24.f;

	/** The design of the keys shown on rows. Empty: the built-in Prism Key Hint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rows")
	TObjectPtr<UPrismKeyHintStyle> KeyHintStyle;

	/** Text style of a heading. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Headings", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetTypographyTokenOptions"))
	FName HeadingTypography = TEXT("Label.Small");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Headings")
	FPrismColor HeadingColor = FPrismColor(FName(TEXT("Text.Secondary")));

	/** Space around a heading's text. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Headings")
	FMargin HeadingPadding = FMargin(10.f, 8.f, 10.f, 4.f);

	/** A theme number token for each side of Heading Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Headings")
	FPrismSideTokens HeadingPaddingTokens;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Separators")
	FPrismColor SeparatorColor = FPrismColor(FName(TEXT("Border")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Separators")
	FPrismScalar SeparatorThickness = FPrismScalar(FName(TEXT("Border.Thin")), 1.f);

	/** Space around a separator's line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Separators")
	FMargin SeparatorPadding = FMargin(0.f, 4.f);

	/** A theme number token for each side of Separator Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Separators")
	FPrismSideTokens SeparatorPaddingTokens;

	/** Seconds the pointer has to stay on a row before its submenu opens or the one beside it closes. Keys do not wait. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Submenus", meta = (ClampMin = "0"))
	float SubmenuDelay = 0.2f;

	/** Space between a menu and its submenu. Below 0 they overlap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Submenus")
	float SubmenuOffset = -2.f;

	/** The design of the tooltip that says why a row cannot be chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltips")
	TObjectPtr<UPrismTooltipStyle> TooltipStyle;

	/** A tooltip design the theme has by this name. None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tooltips", meta = (EditCondition = "TooltipStyle == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetTooltipStyleOptions"))
	FName TooltipStyleName;

	/** How a menu fades in. It closes at once, so it is never in the way. 0 seconds shows it at once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion")
	FPrismTransition Transition = FPrismTransition(FName(TEXT("Duration.Fast")), 0.1f, FName(TEXT("Easing.Standard")));

	/** A menu or a submenu opens. None is silent, as for each of these. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName OpenSound = TEXT("Sound.Open");

	/** The menu closes with nothing chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName CloseSound = TEXT("Sound.Close");

	/** The highlight moves to another row, by keys or the pointer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName HighlightSound = TEXT("Sound.Hover");

	/** A row is chosen. What the choice opens is heard in its place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName ChooseSound = TEXT("Sound.Click");

	/** A check row is turned on or off. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName ToggleSound = TEXT("Sound.Toggle");
};

/** A shared design for Prism Menus: assign it to many and edit it once. */
UCLASS(BlueprintType)
class PRISMUI_API UPrismMenuStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismMenuLook Look;
};
