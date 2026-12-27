#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Widgets/PrismRadioGroup.h"
#include "PrismTabBar.generated.h"

class UPrismButtonStyle;
class UPrismScrollBox;
class UPrismSection;
class UWidgetSwitcher;

/** How a Prism Tab Bar makes the sub-tabs of one level. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSubTabLevel
{
	GENERATED_BODY()

	/** The button made for a sub-tab of this level. Empty: the bar's Entry Class. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sub-Tabs")
	TSubclassOf<UCommonButtonBase> EntryClass;

	/** The design of the sub-tabs, when they are Prism Buttons. Empty: the one they have. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sub-Tabs")
	TObjectPtr<UPrismButtonStyle> Style;
};

/**
 * A row of tabs, one of which is always selected, that can drive a Widget Switcher or a Prism Scroll Box.
 *
 * It is a Prism Radio Group laid out in a row with a required selection, so everything said there holds: any CommonUI
 * button can be a tab, placed in the designer or added at run time. Link a Widget Switcher and the selected tab's
 * index becomes the switcher's active page. Link a Prism Scroll Box and each tab stands for one of its top-level
 * Prism Sections: choosing a tab scrolls to its section, and scrolling selects the tab of the section being read.
 *
 * Next and previous (for shoulder buttons or keys) are plain functions: bind them to whatever input the screen uses.
 */
UCLASS(meta = (DisplayName = "Prism Tab Bar"))
class PRISMUI_API UPrismTabBar : public UPrismRadioGroup
{
	GENERATED_BODY()

public:
	UPrismTabBar();

	/**
	 * Adds a tab. With a linked switcher, Content (when given) is added to the switcher as the tab's page.
	 * Returns the tab's button.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tab Bar")
	UCommonButtonBase* AddTab(FText Label, UWidget* Content = nullptr);

	/** The switcher whose active page follows the selected tab. Pages are matched to tabs by index. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tab Bar")
	void SetLinkedSwitcher(UWidgetSwitcher* InSwitcher);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Tab Bar")
	UWidgetSwitcher* GetLinkedSwitcher() const { return LinkedSwitcher.Get(); }

	/**
	 * The scroll box whose sections the tabs stand for: choosing a tab scrolls to its section, and scrolling selects the
	 * tab of the section being read (or of the nearest section around it that has a tab). A tab bar with no tabs when
	 * it is linked makes one per top-level section, labelled with the section's Title, plus one under its parent's tab
	 * for each sub-section with Show As Sub-Tab, and keeps them in step as sections come and go. Tabs placed by hand
	 * stand for the top-level sections, matched by index. Null unlinks.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tab Bar")
	void SetLinkedScrollBox(UPrismScrollBox* InScrollBox);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Tab Bar")
	UPrismScrollBox* GetLinkedScrollBox() const { return LinkedScrollBox.Get(); }

	/** True when the tabs were made from the linked scroll box's sections. */
	bool HasTabsFromSections() const { return bTabsFromSections; }

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tab Bar")
	void SelectNextTab(bool bWrap = true);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Tab Bar")
	void SelectPreviousTab(bool bWrap = true);

protected:
	//~ UPrismRadioGroup
	virtual TSubclassOf<UCommonButtonBase> GetDefaultEntryClass() const override;
	virtual void InitializeOption(UCommonButtonBase* Option, const FText& Label) override;
	virtual void HandleGroupSelectionChanged(UCommonButtonBase* Button, int32 Index) override;
	virtual void HandleGroupButtonClicked(UCommonButtonBase* Button, int32 Index) override;

	/** Selects the tab after or before the current one, with the sound of a click on it. */
	void StepTab(bool bForward, bool bWrap);

	/** Shows the selected tab's page in the linked switcher. */
	void SyncSwitcher();

	/** Remakes the tabs made from sections when the sections changed, then selects the tab of the section being read. */
	void HandleLinkedSectionsChanged();

	void HandleLinkedActiveSectionChanged(UPrismSection* Section, int32 SectionIndex);

	/** Makes the tab of a section: of the bar's kind at level 0, else as Sub-Tab Levels says. */
	UCommonButtonBase* AddSectionTab(const FText& Label, int32 Level);

	/** Shows and hides the sub-tabs, and gives the tabs around the selected one their look. */
	void RefreshSectionTabs();

	UPROPERTY(Transient)
	TWeakObjectPtr<UWidgetSwitcher> LinkedSwitcher;

	UPROPERTY(Transient)
	TWeakObjectPtr<UPrismScrollBox> LinkedScrollBox;

	/** Where the label stands in the tabs the bar makes itself. Left suits a vertical bar, whose tabs are all as wide. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab Bar")
	EPrismContentAlignment TabContentAlignment = EPrismContentAlignment::Center;

	/** In a vertical bar made from a scroll box's sections: space before a sub-section's tab, for each level it is in. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab Bar", meta = (ClampMin = "0"))
	float SubTabIndent = 16.f;

	/**
	 * In a bar made from a scroll box's sections: only the sub-tabs of the section being read show (all levels of
	 * them, down to the one being read). Off: every sub-tab always shows.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab Bar", meta = (DisplayName = "Only Active Sub-Tabs"))
	bool bOnlyActiveSubTabs = false;

	/** While a sub-tab is selected, the tab it belongs to shows the Selected look too. For tabs that are Prism controls. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab Bar")
	bool bParentTabsLookSelected = false;

	/**
	 * How sub-tabs made from a scroll box's sections are made, by level: the first entry for the sub-tabs of a top-level
	 * section, the second for theirs. Levels deeper than the list use its last entry. Empty: like the other tabs.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tab Bar", meta = (DisplayName = "Sub-Tab Levels"))
	TArray<FPrismSubTabLevel> SubTabLevels;

private:
	/** The tab standing for the section, or for the nearest section around it that has one; INDEX_NONE if none does. */
	int32 FindTabForSection(const UPrismSection* Section) const;

	/** The section each tab stands for, by tab index. */
	TArray<TWeakObjectPtr<UPrismSection>> TabSections;

	/** For tabs made from sections: how many tabbed sections each tab's section sits in, to remake them only on change. */
	TArray<int32> SectionTabLevels;

	FDelegateHandle SectionsChangedHandle;
	FDelegateHandle ActiveSectionChangedHandle;

	/** The titles the tabs were made with, to remake them only when something changed. */
	TArray<FText> SectionTabTitles;
	bool bTabsFromSections = false;

	/** Set while the tabs follow the scroll box, so a tab selected that way does not scroll it again. */
	bool bFollowingScrollBox = false;
};
