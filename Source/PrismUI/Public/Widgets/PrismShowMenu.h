#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "PrismShowMenu.generated.h"

class APlayerController;
class UPrismMenu;
class UPrismMenuItem;
class UPrismMenuStyle;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismShowMenuPin, FName, ItemId, UPrismMenuItem*, Item);

/** The Show Prism Menu node: opens a menu and goes on from On Chosen with the chosen row, or from On Cancelled. */
UCLASS()
class PRISMUI_API UPrismShowMenuAction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	/**
	 * Opens a Prism Menu. A widget whose menu opens by a right click or a key has the Prism Menu component instead.
	 *
	 * @param Items         Its lines, in order, from the Make Prism Menu nodes.
	 * @param ForWidget     What the menu is for: it opens over this widget, in its theme. Empty opens it at the pointer.
	 * @param Style         The menu's design. Empty uses the style name.
	 * @param StyleName     A style the theme has by this name. None uses the theme's Menu.Default, or the built-in design.
	 * @param OwningPlayer  The player whose input it takes. Empty uses the widget's player, or the first local one.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu", meta = (BlueprintInternalUseOnly = "true", WorldContext = "WorldContextObject",
		DisplayName = "Show Prism Menu", AdvancedDisplay = "Style,StyleName,OwningPlayer"))
	static UPrismShowMenuAction* ShowPrismMenu(UObject* WorldContextObject, const TArray<UPrismMenuItem*>& Items, UWidget* ForWidget, UPrismMenuStyle* Style,
		UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetMenuStyleOptions")) FName StyleName, APlayerController* OwningPlayer);

	/** A row was chosen. The menu has closed by then. Runs for every check row turned over too, and then it is still open. */
	UPROPERTY(BlueprintAssignable)
	FPrismShowMenuPin OnChosen;

	/** The menu closed and nothing was chosen in it. */
	UPROPERTY(BlueprintAssignable)
	FPrismShowMenuPin OnCancelled;

	/** The menu the node opened, once it has run. */
	UPrismMenu* GetMenu() const { return Menu; }

	//~ UBlueprintAsyncActionBase
	virtual void Activate() override;

private:
	UFUNCTION()
	void HandleChosen(FName ItemId, UPrismMenuItem* Item);

	UFUNCTION()
	void HandleClosed();

	UPROPERTY()
	TObjectPtr<UObject> WorldContext;

	UPROPERTY()
	TArray<TObjectPtr<UPrismMenuItem>> Items;

	UPROPERTY()
	TObjectPtr<UWidget> ForWidget;

	UPROPERTY()
	TObjectPtr<UPrismMenuStyle> Style;

	UPROPERTY()
	TObjectPtr<APlayerController> OwningPlayer;

	UPROPERTY()
	TObjectPtr<UPrismMenu> Menu;

	FName StyleName;
	bool bChosen = false;
};
