#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismNamedStyle.h"
#include "Styles/PrismSectionStyle.h"
#include "PrismSection.generated.h"

class UCommonButtonBase;
class UNamedSlot;
class UPrismIndicator;
class UPrismReveal;
class UPrismStateShape;
class UPrismText;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPrismSectionExpandedEvent, bool, bExpanded);

/**
 * A titled part of a long page, such as one category of a settings menu: a background, a title, a description and a
 * Named Slot "Content" for what the section holds.
 *
 * Put sections in a Prism Scroll Box, at any depth, and the box finds them: it can scroll to one, tells which one is
 * being read, and marks that one active (its background shows the look's Selected state). A section inside another
 * section's Content is a sub-section. A Prism Tab Bar linked to the box makes a tab for each top-level section.
 *
 * With Collapsible the player opens and closes it by its header. A closed section keeps its tab, and scrolling to it
 * (from the tab, or with Scroll To Section) opens it.
 *
 * As it is, it builds a ready layout. For a design of your own make a Blueprint from it (a new one starts with the
 * ready layout) and use that Blueprint everywhere: name a Prism State Shape "Background", Prism Texts "TitleText" and
 * "DescriptionText" and a Named Slot "Content" to have them filled and styled; each is optional. So are the parts of a
 * section that closes: a button "Toggle" (a Prism Section Toggle, or any Prism Button), a Prism Indicator "Arrow" and a
 * Prism Reveal "ContentReveal" around the content; without a reveal the content goes at once. The look (Style or Look)
 * drives the parts it knows by name; rename a part to design it by hand. Is Section Active and On Active Changed tell a
 * Blueprint design when to show the active state its own way.
 */
UCLASS(meta = (DisplayName = "Prism Section"))
class PRISMUI_API UPrismSection : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/** The name of the Named Slot that holds the section's content. */
	static const FName ContentSlotName;

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetTitle(const FText& InTitle);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	FText GetTitle() const { return Title; }

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetDescription(const FText& InDescription);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	FText GetDescription() const { return Description; }

	/** Sets Show As Sub-Tab. Then call Refresh Sections on the Prism Scroll Box, so a linked tab bar remakes its tabs. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetShowAsSubTab(bool bInShowAsSubTab) { bShowAsSubTab = bInShowAsSubTab; }

	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	bool GetShowAsSubTab() const { return bShowAsSubTab; }

	/** Lets the player open and close the section by its header. Without it the content always shows. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetCollapsible(bool bInCollapsible);

	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	bool IsCollapsible() const { return bCollapsible; }

	/** Opens (true) or closes a Collapsible section. On Expanded Changed fires when that is a change. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetExpanded(bool bInExpanded);

	/** Whether a Collapsible section is open. One that is not Collapsible shows its content either way. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	bool IsExpanded() const { return bExpanded; }

	/** Whether the content shows: the section is open, or cannot be closed. */
	bool IsContentShown() const { return !bCollapsible || bExpanded; }

	/**
	 * Has the content at its full height at once, opening the section when it is closed. False when it was already.
	 * Its Prism Scroll Box calls this before it scrolls to the section: where to stop depends on the height.
	 */
	bool OpenNow();

	/** The section was opened or closed, by the player or from code. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Section")
	FPrismSectionExpandedEvent OnExpandedChanged;

	/** Uses a style asset for the section's design. Null returns to the Style Name, else the theme's default style, else the Look below. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetStyle(UPrismSectionStyle* InStyle);

	/** Uses a style the theme has by this name. None returns to the Look. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetStyleName(UPARAM(meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSectionStyleOptions")) FName InName);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Section")
	void SetLook(const FPrismSectionLook& InLook);

	/** The look in use: the style asset's, or the widget's own. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	const FPrismSectionLook& GetEffectiveLook() const;

	/** True while this section, or a sub-section inside it, is the one being read in its Prism Scroll Box. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Section")
	bool IsSectionActive() const { return bSectionActive; }

	/** Marks the section active or not. Its Prism Scroll Box calls this; bAnimate false jumps to the new look. */
	void SetSectionActive(bool bInActive, bool bAnimate = true);

	UPrismStateShape* GetBackground() const { return Background; }
	UPrismText* GetTitleText() const { return TitleText; }
	UPrismText* GetDescriptionText() const { return DescriptionText; }
	UNamedSlot* GetContentSlot() const { return Content; }
	UCommonButtonBase* GetToggle() const { return Toggle; }
	UPrismIndicator* GetArrow() const { return Arrow; }
	UPrismReveal* GetContentReveal() const { return ContentReveal; }

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ INamedSlotInterface
	virtual void GetSlotNames(TArray<FName>& SlotNames) const override;

	//~ UWidget
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;
#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

	//~ IPrismThemedWidget
	virtual void HandleThemeChanged() override;

protected:
	//~ UWidget
	virtual TSharedRef<SWidget> RebuildWidget() override;

	/** The section became active or stopped being active. For a Blueprint design's own way of showing it. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Prism UI|Section", meta = (DisplayName = "On Active Changed"))
	void BP_OnActiveChanged(bool bActive);

	/** Builds the layout of a section that has no Blueprint. */
	void BuildDefaultWidgetTree();

	/** Applies the look to the parts it knows by name, built by the class or in a Blueprint. */
	void ApplyLook();

	/** Fills the texts, and hides the ones with nothing to say. */
	void ApplyTexts();

	/** Shows the active state on the background. */
	void ApplyActiveState(bool bAnimate);

	/** Shows whether the section is open, and whether it can be closed at all. */
	void ApplyExpanded(bool bAnimate);

	/** What the section is called: its heading, and the label of its tab in a linked Prism Tab Bar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	FText Title;

	/** A line or two under the title. Empty shows none. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (MultiLine = "true"))
	FText Description;

	/**
	 * For a section inside another section: a Prism Tab Bar that makes its tabs from the scroll box's sections gives it
	 * a tab of its own, under its parent's tab (indented in a vertical bar). Top-level sections always have a tab.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism", meta = (DisplayName = "Show As Sub-Tab"))
	bool bShowAsSubTab = false;

	/** The player can open and close the section by clicking its header, or with the gamepad's accept on it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism")
	bool bCollapsible = false;

	/**
	 * Whether a Collapsible section is open. A view model can bind to it both ways, to keep it for the next time. In the
	 * designer a closed section opens while something in its content is selected.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, FieldNotify, Getter = "IsExpanded", Setter = "SetExpanded", BlueprintGetter = "IsExpanded", BlueprintSetter = "SetExpanded", Category = "Prism", meta = (EditCondition = "bCollapsible"))
	bool bExpanded = true;

	/** The section's design as an asset. When set, it replaces the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismSectionStyle> Style;

	/**
	 * A style the theme has by this name (its Styles list), so another theme can give the section another design. None, or a
	 * name the theme does not have: the theme's Section.Default while the Look below is unchanged, or else the Look. Not used
	 * while a Style is set.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetSectionStyleOptions"))
	FName StyleName;

	/** This section's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismSectionLook Look;

#if WITH_EDITORONLY_DATA
	/** Shows the active look in the designer, to design it without running the game. Not used at runtime. */
	UPROPERTY(EditAnywhere, Category = "Preview")
	bool bPreviewActive = false;
#endif

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismStateShape> Background;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> TitleText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismText> DescriptionText;

	/** Holds the section's content. Its name is the slot's name: the engine fills Named Slots by the property's name. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UNamedSlot> Content;

	/** What opens and closes a Collapsible section. Hidden in one that is not. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UCommonButtonBase> Toggle;

	/** Shows whether a Collapsible section is open: its Selected state. Hidden in one that is not Collapsible. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismIndicator> Arrow;

	/** Opens and closes the content. Without one the content is there or not. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Prism", meta = (BindWidgetOptional))
	TObjectPtr<UPrismReveal> ContentReveal;

private:
	/** The theme's style for the Style Name. */
	UPROPERTY(Transient)
	FPrismNamedStyle NamedStyle;

	/** Opens or closes the section and tells everyone, when that is a change. */
	void ChangeExpanded(bool bInExpanded, bool bAnimate);

	FPrismThemeBinding ThemeBinding;
	bool bSectionActive = false;
	/** The section hid the Content slot itself, in a design without a reveal. */
	bool bContentHidden = false;
};
