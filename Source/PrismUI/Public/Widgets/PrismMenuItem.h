#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "UObject/Object.h"
#include "PrismMenuItem.generated.h"

class UInputAction;

/** What a line of a Prism Menu is. */
UENUM(BlueprintType)
enum class EPrismMenuItemKind : uint8
{
	/** Something to choose, or the way into a submenu. */
	Item,
	/** Turned on and off. Choosing it leaves the menu open, so several can be changed in one go. */
	Check,
	/** A text over the rows below it. */
	Heading,
	/** A line between two groups of rows. */
	Separator
};

/** One line of a Prism Menu. The menu shows it; what choosing it does is up to the game, which knows it by its Id. */
UCLASS(BlueprintType, EditInlineNew)
class PRISMUI_API UPrismMenuItem : public UObject
{
	GENERATED_BODY()

public:
	/** Makes a row to choose. Set its other properties on the result. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu", meta = (DisplayName = "Make Prism Menu Item", AdvancedDisplay = "bDanger,bEnabled,DisabledReason"))
	static UPrismMenuItem* MakePrismMenuItem(FName Id, FText Text, FName Icon, bool bDanger = false, bool bEnabled = true, FText DisabledReason = FText());

	/** Makes a row that is turned on and off. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu", meta = (DisplayName = "Make Prism Menu Check"))
	static UPrismMenuItem* MakePrismMenuCheck(FName Id, FText Text, bool bChecked);

	/** Makes a row that opens a submenu. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu", meta = (DisplayName = "Make Prism Submenu"))
	static UPrismMenuItem* MakePrismSubmenu(FText Text, FName Icon, const TArray<UPrismMenuItem*>& Children);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu", meta = (DisplayName = "Make Prism Menu Heading"))
	static UPrismMenuItem* MakePrismMenuHeading(FText Text);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu", meta = (DisplayName = "Make Prism Menu Separator"))
	static UPrismMenuItem* MakePrismMenuSeparator();

	/** Whether the highlight goes to this line: an item or a check, also one that cannot be chosen now. */
	bool IsRow() const { return Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check; }
	bool HasSubmenu() const { return Kind == EPrismMenuItemKind::Item && !Children.IsEmpty(); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item")
	EPrismMenuItemKind Kind = EPrismMenuItemKind::Item;

	/** What the menu reports when this row is chosen. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check", EditConditionHides))
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "Kind != EPrismMenuItemKind::Separator", EditConditionHides))
	FText Text;

	/** An icon of the theme, in the row's text colour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "Kind == EPrismMenuItemKind::Item", EditConditionHides, GetOptions = "PrismUI.PrismThemeLibrary.GetIconTokenOptions"))
	FName Icon;

	/** Whether a check row is on. The menu turns it over when the row is chosen, before it tells the game. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "Kind == EPrismMenuItemKind::Check", EditConditionHides))
	bool bChecked = false;

	/** A row that destroys or loses something: it has the style's Danger Color. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "Kind == EPrismMenuItemKind::Item", EditConditionHides))
	bool bDanger = false;

	/** Off: the row is greyed and cannot be chosen. To leave it out altogether, do not give it to the menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check", EditConditionHides))
	bool bEnabled = true;

	/** Why the row cannot be chosen, in a tooltip while it is highlighted. Empty shows none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", meta = (EditCondition = "!bEnabled && (Kind == EPrismMenuItemKind::Item || Kind == EPrismMenuItemKind::Check)", EditConditionHides))
	FText DisabledReason;

	/** Shows this action's key on the row, for the device in use. Pressing it while the menu is open chooses the row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", AdvancedDisplay)
	TObjectPtr<UInputAction> InputAction;

	/** Shows this key on the row, when no Input Action is set. Pressing it while the menu is open chooses the row. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu Item", AdvancedDisplay)
	FKey Key;

	/** The rows of the submenu this row opens. Empty: the row is something to choose. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Instanced, Category = "Menu Item", meta = (EditCondition = "Kind == EPrismMenuItemKind::Item", EditConditionHides))
	TArray<TObjectPtr<UPrismMenuItem>> Children;
};
