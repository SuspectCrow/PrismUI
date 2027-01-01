#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismMotion.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismMenuStyle.h"
#include "Styles/PrismNamedStyle.h"
#include "Widgets/PrismMenuHighlight.h"
#include "Widgets/PrismMenuItem.h"
#include "PrismMenu.generated.h"

class APlayerController;
class FActiveTimerHandle;
class SWidget;
class UPrismMenuRow;
class UPrismShape;
class UPrismTooltipPresenter;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismMenuChosenEvent, FName, ItemId, UPrismMenuItem*, Item);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPrismMenuClosedEvent);

/**
 * An open menu on the viewport: what a right click on an item, a player or a map marker offers. Add a Prism Menu component
 * to the widget, or open one with the Show Prism Menu node.
 *
 * It has one highlight, which the pointer, the arrows, Tab and the gamepad all move. Enter or the gamepad's accept button
 * chooses; right goes into a submenu, left or Back out of it; Back, or focus going anywhere else, closes the menu. The
 * keyboard focus stays on the first menu while submenus are open, and goes back to where it was when the menu closes.
 *
 * It is made when it opens and dropped when it closes, and does no work while nothing moves. A submenu is another one of
 * these. A menu with more rows than fit on the screen is cut off at the bottom: group them in submenus.
 */
UCLASS(NotBlueprintable, HideDropdown, meta = (DisplayName = "Prism Menu"))
class PRISMUI_API UPrismMenu : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismMenu(const FObjectInitializer& ObjectInitializer);

	/**
	 * Opens a menu, and closes the one its player has open. Null when there is nothing to show or no world to show it in.
	 *
	 * @param Items       Its lines, in order.
	 * @param ForWidget   What the menu is for: it opens over this widget and takes its theme. Empty opens it at the pointer.
	 * @param bAtPointer  Opens it at the pointer even with a widget.
	 */
	static UPrismMenu* Show(UObject* WorldContextObject, const TArray<UPrismMenuItem*>& InItems, UWidget* ForWidget = nullptr, bool bAtPointer = false,
		UPrismMenuStyle* InStyle = nullptr, FName InStyleName = NAME_None, APlayerController* OwningPlayer = nullptr);

	/** Closes the menu and its submenus with nothing chosen. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu")
	void Close();

	/** Shows the items as they are now, after the game changed a text, a check or whether one can be chosen. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Menu")
	void RefreshItems();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Menu")
	bool IsOpen() const { return bOpen; }

	/**
	 * A row was chosen, in the menu or in a submenu. The menu has closed by then and given the focus back, so what this
	 * opens may take it; after a check row it is still open, and shows the items anew after this.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Menu")
	FPrismMenuChosenEvent OnItemChosen;

	/** The menu has closed, whether or not something was chosen. Comes last. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Menu")
	FPrismMenuClosedEvent OnClosed;

	/** Gives a menu its lines and its look, without showing it. Show does this itself. */
	void Setup(const TArray<UPrismMenuItem*>& InItems, UPrismMenuStyle* InStyle, FName InStyleName, const UWidget* InThemeParent);

	/** The look of the whole menu, submenus included. */
	const FPrismMenuLook& GetEffectiveLook() const;

	/** The first menu, which holds the focus and reads the keys. This one when it is not a submenu. */
	UPrismMenu* GetRootMenu();
	UPrismMenu* GetSubmenu() const { return Submenu; }
	/** The menu the keys move the highlight of: the one it was last moved in. */
	UPrismMenu* GetActiveMenu();

	UPrismMenuRow* GetRow(int32 Index) const { return Rows.IsValidIndex(Index) ? Rows[Index].Get() : nullptr; }
	int32 GetHighlightedIndex() const { return HighlightedIndex; }
	UPrismShape* GetPanel() const { return Panel; }

	/** The pointer is on a row: moves the highlight there, and its submenu opens after a moment. */
	void PointAt(int32 Index, FVector2D PointerPosition);
	void PressRow(int32 Index);
	void ReleaseRow(int32 Index);

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ UWidget
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	//~ IPrismThemedWidget
	virtual const UWidget* GetThemeParent() const override { return ThemeParent.Get(); }
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	//~ UUserWidget
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FNavigationReply NativeOnNavigation(const FGeometry& InGeometry, const FNavigationEvent& InNavigationEvent, const FNavigationReply& InDefaultReply) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnRemovedFromFocusPath(const FFocusEvent& InFocusEvent) override;

	void BuildDefaultWidgetTree();

private:
	friend struct FPrismMenuTestAccess;

	/** Makes the lines anew from the items. */
	void BuildRows();
	/** Puts the menu on the viewport beside a rectangle, in viewport units, and starts its fade. */
	void Place(const FBox2D& Anchor, bool bBeside, int32 ZOrder);

	/**
	 * Where a menu goes, in viewport units: beside a rectangle, or from a point to the side the text runs to and down. It
	 * turns to the other side where the screen ends, and always lies inside it.
	 */
	static FVector2D ComputePosition(const FBox2D& Anchor, FVector2D Size, FVector2D ScreenSize, bool bBeside, float Offset);

	/** Does what a key asks, in the active menu. False for a key that means nothing here. */
	bool HandleMenuKey(EPrismMenuKey MenuKey);

	void SetHighlight(int32 Index, EFocusCause Cause);
	/** The next row up (-1) or down (+1), round the ends, past headings and separators. */
	void MoveHighlight(int32 Direction);
	void AcceptHighlighted();
	/** Chooses the row whose key this is, or the key of its action. */
	bool ChooseByKey(const FKey& PressedKey);

	void OpenSubmenu(int32 Index);
	void CloseSubmenu();
	/** Opens the highlighted row's submenu and puts the highlight on its first row. */
	void EnterSubmenu();
	/** Closes the submenu of this menu, or this one when it is a submenu. False when it is neither. */
	bool LeaveSubmenu();
	/** Opens the highlighted row's submenu, or closes the one of another row. */
	void SyncSubmenu();
	void StartSubmenuTimer();
	void StopSubmenuTimer();

	void Choose(UPrismMenuItem& Item);

	/** Takes the menu off the screen and gives the focus back, when it still has it. False when it was closed already. */
	bool TakeDown();

	/** Shows why the highlighted row cannot be chosen, or hides that. */
	void UpdateTooltip();

	UPROPERTY(Transient)
	TObjectPtr<UPrismShape> Panel;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Lines;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrismMenuItem>> Items;

	/** One for each item; null for a heading and a separator. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPrismMenuRow>> Rows;

	UPROPERTY(Transient)
	TObjectPtr<UPrismMenu> Submenu;

	UPROPERTY(Transient)
	TObjectPtr<UPrismMenuStyle> Style;

	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	UPROPERTY(Transient)
	TObjectPtr<UPrismTooltipPresenter> TooltipPresenter;

	FName StyleName;
	TWeakObjectPtr<const UWidget> ThemeParent;
	TWeakObjectPtr<UPrismMenu> ParentMenu;
	/** The parent's row this submenu belongs to. */
	int32 ParentIndex = INDEX_NONE;

	int32 HighlightedIndex = INDEX_NONE;
	int32 PressedIndex = INDEX_NONE;
	bool bOpen = false;

	/** Of the first menu only. */
	FPrismMenuHighlight Highlight;
	TWeakObjectPtr<UPrismMenu> ActiveMenu;
	TWeakPtr<SWidget> PreviousFocus;
	int32 ZOrderInViewport = 0;

	TWeakPtr<FActiveTimerHandle> SubmenuTimer;
	FPrismResolvedTransition Fade;
	float FadeElapsed = 0.f;

	FPrismThemeBinding ThemeBinding;
};
