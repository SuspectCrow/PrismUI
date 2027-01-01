#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismNamedStyle.h"
#include "Styles/PrismSelectStyle.h"
#include "Widgets/PrismTooltip.h"
#include "PrismSelect.generated.h"

class UMenuAnchor;
class UPrismSelectHeader;
class UPrismSelectMenu;
class UPrismSelectOption;
class UPrismTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismSelectSelectionChangedEvent, UObject*, Item, bool, bIsSelected);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismSelectOpenChangedEvent, bool, bIsOpen);

/**
 * A dropdown to choose one item, or several, from a list.
 *
 * Items are objects, so an item can carry anything; Add Option makes simple labelled ones. Each row is a widget of
 * Entry Class, so a row can look like anything too: an image, two lines of text, a badge. The list creates rows only
 * for what is visible, so long lists are fine. A search field can filter the list by the items' text.
 *
 * The select owns the items and the selection; the dropdown is only a view of them and exists while it is open.
 * That is why items and selection can be set at any time, also before the widget is on screen.
 *
 * Its design (header, dropdown panel, built-in rows) comes from a Style asset or its own Look, like other Prism
 * widgets; a Theme Override applies to the select, its dropdown and its rows.
 */
UCLASS(meta = (DisplayName = "Prism Select"))
class PRISMUI_API UPrismSelect : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismSelect(const FObjectInitializer& ObjectInitializer);

	//~ Appearance

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetStyle(UPrismSelectStyle* InStyle);

	/** Uses a style the theme has by this name. None returns to the Look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetStyleName(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSelectStyleOptions")) FName InName);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetLook(const FPrismSelectLook& InLook);

	/** Sets a theme for the select, its dropdown and its rows. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/** The design in use: the Style asset's, or the select's own Look when no style is set. */
	const FPrismSelectLook& GetEffectiveLook() const;

	//~ Items

	/** Adds a simple labelled item and returns it. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	UPrismSelectOption* AddOption(FText Label, FName Value = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void AddItem(UObject* Item);

	/** Replaces all items. Selected items that are not in the new list are deselected. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetItems(const TArray<UObject*>& InItems);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void RemoveItem(UObject* Item);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void ClearItems();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	int32 GetItemCount() const { return Items.Num(); }

	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	UObject* GetItemAt(int32 Index) const;

	/** The option whose Value matches, among items made with Add Option. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	UPrismSelectOption* FindOption(FName Value) const;

	/**
	 * The text an item is shown and searched by. A Prism Select Option gives its label; other objects give their
	 * name. Override it in a Blueprint of this class for items of your own.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "Prism UI|Select")
	FText GetItemText(UObject* Item) const;

	/**
	 * What an item's tooltip says while its row is highlighted; empty shows none. A Prism Select Option gives its
	 * Tooltip. Override it in a Blueprint of this class for items of your own. Rows from an Entry Class show their own.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "Prism UI|Select")
	FPrismTooltipContent GetItemTooltip(UObject* Item) const;

	//~ Selection

	/** The selected item; with several selected, the one selected first. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	UObject* GetSelectedItem() const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	TArray<UObject*> GetSelectedItems() const;

	/** Index of the selected item among the items, or -1. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	int32 GetSelectedIndex() const;

	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	bool IsItemSelected(const UObject* Item) const;

	/** Makes this the only selected item. Null clears the selection. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetSelectedItem(UObject* Item);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetSelectedIndex(int32 Index);

	/** Selects or deselects one item. Without Multi Select, selecting an item deselects the others. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetItemSelected(UObject* Item, bool bSelected);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void ClearSelection();

	/**
	 * What a click on a row does: with Multi Select it toggles the item; otherwise it selects it (or, with Allow
	 * Clear, deselects the selected one) and closes the dropdown.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void ChooseItem(UObject* Item);

	//~ Search

	/** Filters the dropdown to the items whose text contains this, ignoring case. Empty shows all. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void SetSearchText(const FText& InSearchText);

	/** The items the dropdown shows with the current search text. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	TArray<UObject*> GetFilteredItems() const;

	//~ Dropdown

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void Open();

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Select")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	bool IsOpen() const;

	/** What the header shows: the placeholder, the selected item's text, or the selected items' texts joined. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	FText GetDisplayText() const;

	/** The select a row belongs to. For rows made in Blueprint (see Entry Class). */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	static UPrismSelect* FindSelectForEntry(UUserWidget* Entry);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Select")
	bool IsMultiSelect() const { return bMultiSelect; }

	/** Height of a row on screen: Entry Height, more when the player wants larger texts. */
	float GetEntryHeight() const;

	UPrismSelectHeader* GetHeader() const { return Header; }
	UPrismSelectMenu* GetMenu() const { return Menu; }

	/** An item was selected or deselected, by the user or from code. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Select")
	FPrismSelectSelectionChangedEvent OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Select")
	FPrismSelectOpenChangedEvent OnOpenChanged;

	//~ UUserWidget
	virtual bool Initialize() override;
	/** Off: the header shows the look's Disabled state, and an open dropdown closes. */
	virtual void SetIsEnabled(bool bInIsEnabled) override;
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
	virtual FReply NativeOnFocusReceived(const FGeometry& InGeometry, const FFocusEvent& InFocusEvent) override;

	void BuildDefaultWidgetTree();
	/** Connects the anchor and the header to this select, whichever tree they came from. */
	void BindParts();
	void RefreshHeader();

	/** The header is a button of its own: told whether the select is enabled, it shows it and takes no clicks. */
	void SyncHeaderEnabled();

	/** Hands the effective look to the header and, while it is open, to the dropdown and its rows. */
	void RefreshStyle();

	/** Pushes the filtered items and the selection to the dropdown, when there is one. */
	void RefreshMenu();
	bool MatchesSearch(UObject* Item) const;

	UFUNCTION()
	UUserWidget* HandleGetMenuContent();

	UFUNCTION()
	void HandleMenuOpenChanged(bool bIsOpen);

	void HandleHeaderPressed();
	void HandleHeaderClicked();

	/** Shown while nothing is selected. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select")
	FText Placeholder;

	/** Options to start with, as labels. More can be added at run time. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select")
	TArray<FText> DefaultOptions;

	/** Tooltips of the Default Options, matched by position: the text beside an option's row while it is highlighted. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select", AdvancedDisplay, meta = (MultiLine = "true"))
	TArray<FText> DefaultOptionTooltips;

	/** The default option selected at the start. -1 selects none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select", meta = (ClampMin = "-1"))
	int32 DefaultSelectedIndex = -1;

	/** Index of the selected item, or -1; with several selected, of the first one. A view model can bind to it both ways. */
	UPROPERTY(Transient, BlueprintReadWrite, FieldNotify, Getter, Setter, BlueprintGetter = "GetSelectedIndex", BlueprintSetter = "SetSelectedIndex", Category = "Prism UI|Select")
	int32 SelectedIndex = INDEX_NONE;

	/** The widget used for each row. Empty uses the built-in Prism Select Entry. It must implement User Object List Entry. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select", meta = (MustImplement = "/Script/UMG.UserObjectListEntry"))
	TSubclassOf<UUserWidget> EntryClass;

	/** Several items can be selected; the dropdown stays open while choosing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select")
	bool bMultiSelect = false;

	/** Clicking the selected item deselects it. Without it, a single selection can only be changed. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select", meta = (EditCondition = "!bMultiSelect"))
	bool bAllowClear = false;

	/** Shows a search field at the top of the dropdown. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select")
	bool bSearchable = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Select", meta = (EditCondition = "bSearchable"))
	FText SearchHint;

	/** Height of one row. The dropdown is sized from it, because a list cannot measure rows it has not created. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dropdown", meta = (ClampMin = "16"))
	float EntryHeight = 36.f;

	/** The list grows with its items up to this height and scrolls beyond it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dropdown", meta = (ClampMin = "32"))
	float MaxListHeight = 288.f;

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismSelectStyle> Style;

	/**
	 * A style the theme has by this name (its Styles list), so another theme can give the select another design. None, or a
	 * name the theme does not have: the theme's Select.Default while the Look below is unchanged, or else the Look. Not used
	 * while a Style is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetSelectStyleOptions"))
	FName StyleName;

	/** This select's own design. Used when no Style asset is set. Rows from an Entry Class keep their own design. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismSelectLook Look;

	/** A theme for the select, its dropdown and its rows. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> Items;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UObject>> SelectedItems;

	/** The dropdown's anchor. In a Blueprint, a Menu Anchor named "Anchor" (a new Blueprint starts with one). */
	UPROPERTY(Transient, meta = (BindWidgetOptional))
	TObjectPtr<UMenuAnchor> Anchor;

	/** The button that opens the dropdown. In a Blueprint, a Prism Select Header named "Header". */
	UPROPERTY(Transient, meta = (BindWidgetOptional))
	TObjectPtr<UPrismSelectHeader> Header;

	UPROPERTY(Transient)
	TObjectPtr<UPrismSelectMenu> Menu;

private:
	/** The theme's style for the Style Name. */
	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** Takes every selected item except Keep out of the selection and returns them, in the order they were selected. */
	TArray<UObject*> DeselectAllExcept(const UObject* Keep);

	/** Updates the header and the dropdown, then tells listeners what changed. */
	void FinishSelectionChange(const TArray<UObject*>& Deselected, UObject* NewlySelected);

	/** Takes over the selected item's index and tells the bindings when it changed. */
	void SyncSelectedIndex();

	FText SearchText;
	bool bDefaultsApplied = false;
	/** Whether the player is choosing an item now, which closes the dropdown. */
	bool bChoosing = false;
	/** Whether the dropdown was open when the header was last pressed: that press closes it, so its click must not open it. */
	bool bOpenWhenPressed = false;
	FPrismThemeBinding ThemeBinding;
};
