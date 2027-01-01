#pragma once

#include "CoreMinimal.h"
#include "Extensions/UIComponent.h"
#include "Widgets/PrismMenuItem.h"
#include "PrismMenuComponent.generated.h"

class UPrismMenu;
class UPrismMenuComponent;
class UPrismMenuStyle;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismMenuOpeningEvent, UPrismMenuComponent*, Component);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismMenuComponentChosenEvent, FName, ItemId, UPrismMenuItem*, Item);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPrismMenuComponentClosedEvent);

/**
 * Gives the widget it is added to a context menu: Add Component > Prism Menu in the Widget Blueprint's Details panel.
 *
 * It opens at the pointer by a right click on the widget, and over the widget by the Menu Action of Project Settings >
 * Prism UI (the gamepad's top face button), the keyboard's Menu key or Shift+F10 while the focus is in it. Of two such
 * widgets inside each other the inner one's opens. Its rows are the Items set here, or those the game gives in On Menu
 * Opening: what an item can do right now. On a list it is the menu of its items: see Get List Item.
 *
 * In the graph it is a variable named after itself and its widget. It is added in the designer only: the engine has no way
 * to add one in the game. Its widget has to notice the pointer: a Prism Text or a Prism Icon needs the Visibility Visible.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Menu"))
class PRISMUI_API UPrismMenuComponent : public UUIComponent
{
	GENERATED_BODY()

public:
	/** Gives the menu its rows. Call it in On Menu Opening, or whenever they change; an open menu is not touched. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu")
	void SetItems(const TArray<UPrismMenuItem*>& InItems);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Menu")
	TArray<UPrismMenuItem*> GetItems() const { return ObjectPtrDecay(Items); }

	/** Opens the menu over the widget, as its key does. Also for a button that says so, where nobody would look for a menu. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu")
	void OpenMenu();

	/** Opens the menu at the pointer, as a right click does. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu")
	void OpenMenuAtPointer();

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu")
	void CloseMenu();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Menu")
	bool IsMenuOpen() const;

	/** The open menu, or none. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Menu")
	UPrismMenu* GetMenu() const { return Menu; }

	/**
	 * On a list view, tile view or tree view: the item the menu was opened for, which On Menu Opening looks at. That is the
	 * one under the pointer, which a right click also selects, or the selected one when a key opened the menu. None beside
	 * the items, and on any other widget.
	 */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Menu")
	UObject* GetListItem() const { return ListItem; }

	/** The menu is about to open: the time to give it the rows that fit now. With none it does not open. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Menu")
	FPrismMenuOpeningEvent OnMenuOpening;

	/** A row was chosen. The menu has closed by then, and the focus is back on the widget; after a check row it is open. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Menu")
	FPrismMenuComponentChosenEvent OnItemChosen;

	/** The menu has closed, whether or not something was chosen. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Menu")
	FPrismMenuComponentClosedEvent OnMenuClosed;

	void SetStyle(UPrismMenuStyle* InStyle) { Style = InStyle; }

	//~ UUIComponent
	virtual TSharedRef<SWidget> RebuildWidgetWithContent(TSharedRef<SWidget> Content) override;
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValidForOwner(const UWidget* OwnerWidget, FDataValidationContext& Context) const override;
#endif

protected:
	//~ UUIComponent
	virtual void OnConstruct() override;
	virtual void OnDestruct() override;

	/** The rows. Empty when the game gives them in On Menu Opening. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category = "Menu")
	TArray<TObjectPtr<UPrismMenuItem>> Items;

	/** The menu's design. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TObjectPtr<UPrismMenuStyle> Style;

	/**
	 * A design the theme has by this name (its Styles list). None, or a name the theme does not have:
	 * the theme's Menu.Default, or else the built-in design.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetMenuStyleOptions"))
	FName StyleName;

private:
	void Open(bool bAtPointer);

	/** Finds the item of a list the menu is for. Returns what the menu opens over: its entry, or the whole widget. */
	UWidget& FindListItem(UWidget& Host, bool bAtPointer);

	UFUNCTION()
	void HandleChosen(FName ItemId, UPrismMenuItem* Item);

	UFUNCTION()
	void HandleClosed();

	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UPrismMenu> Menu;

	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UObject> ListItem;

	bool bListening = false;
};
