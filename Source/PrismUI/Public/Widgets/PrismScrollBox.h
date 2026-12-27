#pragma once

#include "CoreMinimal.h"
#include "Components/ScrollBox.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Core/PrismScrollSections.h"
#include "Core/PrismThemeRegistry.h"
#include "Styles/PrismScrollStyle.h"
#include "PrismScrollBox.generated.h"

class FActiveTimerHandle;
class SPrismScrollBar;
class SPrismScrollBox;
class SPrismScrollFrame;
class UPrismSection;
class UPrismTheme;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPrismActiveSectionChangedEvent, UPrismSection*, Section, int32, SectionIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPrismSectionsChangedEvent);
DECLARE_MULTICAST_DELEGATE_TwoParams(FPrismActiveSectionChangedNative, UPrismSection* /*Section*/, int32 /*SectionIndex*/);

/**
 * The engine's Scroll Box with a Prism scroll bar.
 *
 * Children, slots, scrolling, wheel and touch handling, navigation and focus are the engine's Scroll Box, unchanged;
 * its settings are all there. What Prism adds is the bar: a track and a thumb drawn as Prism shapes with theme tokens,
 * that can grow under the pointer, sit beside the content or over its edge, and show always, only when there is
 * something to scroll, or only for a moment after a scroll (Auto Hide). The engine's own bar settings are replaced by
 * these. Wheel scrolling is animated by default.
 *
 * Prism Sections inside it, at any depth, are found by themselves: Scroll To Section moves to one, and the box tells
 * which one is being read (On Active Section Changed) and marks it active. A Prism Tab Bar can be linked to it.
 */
UCLASS(meta = (DisplayName = "Prism Scroll Box"))
class PRISMUI_API UPrismScrollBox : public UScrollBox, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	UPrismScrollBox(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetStyle(UPrismScrollStyle* InStyle);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetLook(const FPrismScrollLook& InLook);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetBarVisibility(EPrismScrollBarVisibility InVisibility);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetBarPlacement(EPrismScrollBarPlacement InPlacement);

	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetShowEdgeShadows(bool bInShow);

	/** Sets a theme for this widget. Null follows the surrounding theme again. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Theme")
	void SetThemeOverride(UPrismTheme* InTheme);

	/**
	 * Scrolls until the section's start is Section Offset past the start of the box, or as close as the content allows,
	 * and makes it the active section at once. With bAnimate it moves with Scroll Transition, and any other scroll (the
	 * wheel, the bar, the stick, focus moving) stops it there. Called before the box is laid out, it scrolls once it is.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void ScrollToSection(UPrismSection* Section, bool bAnimate = true);

	/** Scroll To Section for a top-level section by its number: 0 for the first. It is also its tab's index in a linked Prism Tab Bar. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void ScrollToSectionIndex(int32 SectionIndex, bool bAnimate = true);

	/**
	 * Makes a section (or a sub-section) the active one without scrolling: a linked Prism Tab Bar selects its tab, and
	 * On Active Section Changed is called. It stays until the content is scrolled, the focus or the pointer (Active
	 * Section Follows Pointer) moves to another section, or this is called again. None: back to the section being read.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetActiveSection(UPrismSection* Section);

	/** Turns Active Section Follows Pointer on or off. */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void SetActiveSectionFollowsPointer(bool bInFollows);

	/** The Prism Sections in the box in order: the top-level ones, or all, each followed by its sub-sections. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Scroll Box")
	TArray<UPrismSection*> GetSections(bool bIncludeSubSections = false) const;

	/** The section being read: the deepest one, so a sub-section while the reader is in one. Null when there is none. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Scroll Box")
	UPrismSection* GetActiveSection() const;

	/** The number of the active section's top-level section (its tab's index), or -1. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Scroll Box")
	int32 GetActiveSectionIndex() const;

	/** The section in this box that the section sits in, or null for a top-level section or one not in this box. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Scroll Box")
	UPrismSection* GetParentSection(const UPrismSection* Section) const;

	/**
	 * Looks for the box's sections again and tells listeners (On Sections Changed). The box does this itself when its
	 * children change or its content changes size; call it after a change that does neither, such as a section's new
	 * title or Show As Sub-Tab for a linked tab bar.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Scroll Box")
	void RefreshSections();

	/** True while Scroll To Section is moving the content. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Scroll Box")
	bool IsScrollingToSection() const { return bScrollingToSection; }

	/** The section being read changed. Section Index is the number of its top-level section (its tab's index), or -1. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Scroll Box")
	FPrismActiveSectionChangedEvent OnActiveSectionChanged;

	/** Sections were added, removed or reordered. */
	UPROPERTY(BlueprintAssignable, Category = "Prism UI|Scroll Box")
	FPrismSectionsChangedEvent OnSectionsChanged;

	/** C++ forms of the two events above. */
	FPrismActiveSectionChangedNative& OnActiveSectionChangedNative() { return ActiveSectionChangedNative; }
	FSimpleMulticastDelegate& OnSectionsChangedNative() { return SectionsChangedNative; }

	/**
	 * Finds and measures the sections when the content changed, then works out the active one. The scroll box calls
	 * this after each of its ticks, with its geometry; tests call it directly.
	 */
	void UpdateSections(const FGeometry& ScrollBoxGeometry);

	/** Moves Scroll To Section's animation on by DeltaSeconds. Its timer calls this every frame; tests call it directly. */
	void AdvanceSectionScroll(float DeltaSeconds);

	const FPrismScrollLook& GetEffectiveLook() const;

	/** The states the thumb currently shows. */
	EPrismWidgetState GetThumbStateFlags() const;

	TSharedPtr<SPrismScrollBar> GetPrismScrollBar() const { return MyBar; }
	TSharedPtr<SPrismScrollFrame> GetScrollFrame() const { return MyFrame; }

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

	//~ UPanelWidget
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

	/**
	 * Resolves the track, the edge strips and the measurements with the current theme and hands them to Slate, with
	 * the bar's placement and the right stick.
	 */
	void ApplyLook();

	/** Resolves the thumb for the current states. bAnimate plays the look's transition. */
	void ApplyThumb(bool bAnimate);

	void HandleBarInteractionChanged();

	/** A shared design. When set, it is used instead of the Look below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<UPrismScrollStyle> Style;

	/** This widget's own design. Used when no Style asset is set. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Appearance", meta = (EditCondition = "Style == nullptr"))
	FPrismScrollLook Look;

	/** When the bar shows: always, only when there is something to scroll, or only for a moment after a scroll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	EPrismScrollBarVisibility BarVisibility = EPrismScrollBarVisibility::WhenNeeded;

	/** Beside the content (the content gets narrower) or over its edge (the content keeps its size). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	EPrismScrollBarPlacement BarPlacement = EPrismScrollBarPlacement::Beside;

	/** Beside: space between the content and the bar. Overlay: space between the bar and the content's edge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar", meta = (ClampMin = "0"))
	float BarGap = 4.f;

	/** Strips over the content at the edges that have more beyond them. Their look is the style's Edge Shadow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Scroll Bar")
	bool bShowEdgeShadows = true;

	/**
	 * The gamepad's right stick scrolls (up and down, or left and right for a horizontal box) while focus is in the box
	 * or on it. For content with nothing focusable, such as a long text, turn on Is Focusable so the box can take focus.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Gamepad")
	bool bRightStickScroll = true;

	/** Slate units per second with the stick tilted all the way. The same at any frame rate. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Gamepad", meta = (ClampMin = "0", EditCondition = "bRightStickScroll"))
	float RightStickSpeed = 1200.f;

	/**
	 * Space kept before a section scrolled to (above it, or left of it in a horizontal box). It is also where reading is
	 * measured: a section becomes the active one once its start passes this far into the box.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Sections", meta = (ClampMin = "0"))
	float SectionOffset = 0.f;

	/**
	 * Adds empty space after the content, just enough that the last section's start can also scroll to Section Offset.
	 * Every section is then read for as long as its own length, and choosing any section brings it to the top. Without
	 * it, sections that start too close to the end share the last stretch of the scroll. Only when the content is longer
	 * than the box.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Sections")
	bool bEndSpaceForSections = false;

	/**
	 * The section under the mouse pointer is the active one, and stays it when the pointer leaves the box, until the
	 * content is scrolled some other way. Between two sections the last one stays. Keyboard and gamepad are not changed.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Sections")
	bool bActiveSectionFollowsPointer = false;

	/** How Scroll To Section moves the content. 0 seconds jumps there. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Prism|Sections")
	FPrismTransition ScrollTransition = FPrismTransition(TEXT("Duration.Slow"), 0.3f, TEXT("Easing.Standard"));

	/** A theme for this widget. Empty follows the surrounding theme. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Theme")
	TObjectPtr<UPrismTheme> ThemeOverride;

	TSharedPtr<SPrismScrollBar> MyBar;
	TSharedPtr<SPrismScrollFrame> MyFrame;
	TSharedPtr<SPrismScrollBox> MyPrismScrollBox;
	FPrismThemeBinding ThemeBinding;

private:
	/** Finds the sections when the list is out of date. Sections and Spans change together, in tree order, parents first. */
	void EnsureSections() const;

	/** Measures where each section is in the content, from the scroll box's geometry. */
	void MeasureSections(const FGeometry& ScrollBoxGeometry);

	/** Tells listeners the list changed, and lets go of sections that left it. bForce tells them even when it did not. */
	void AnnounceSections(bool bForce = false);

	/** Sizes the end space (End Space For Sections) from the measured sections. */
	void UpdateEndSpace();

	/** Navigation moved focus into the box: the section the focused widget is in becomes the active one. */
	void HandleFocusNavigatedInside(const FWidgetPath& NewFocusPath);

	/** The pointer moved over the content or turned the wheel there; unset when it left the box. */
	void HandlePointerOverContent(const TOptional<FVector2f>& ScreenPosition);

	/** Makes a section active and keeps it so until something else moves the content. */
	void PinSection(UPrismSection* Section);

	FPrismScrollView MakeView() const;
	float AlongScroll(const FVector2f& Vector) const;
	int32 FindSection(const UPrismSection* Section) const;

	/** Makes the section (and the sections it sits in) active, the others not, and reports it when it changed. */
	void ChangeActiveSection(UPrismSection* Section);

	void StartScrollToSection(UPrismSection* Section, bool bAnimate);
	void StopSectionScroll();
	EActiveTimerReturnType HandleSectionScrollTimer(double CurrentTime, float DeltaTime);

	mutable TArray<TWeakObjectPtr<UPrismSection>> Sections;
	mutable TArray<FPrismSectionSpan> Spans;
	mutable bool bSectionsDirty = true;
	mutable bool bSectionsMeasured = false;
	/** The list as last told to listeners. */
	TArray<TWeakObjectPtr<UPrismSection>> AnnouncedSections;
	float MeasuredContentLength = -1.f;
	float MeasuredViewLength = -1.f;

	TWeakObjectPtr<UPrismSection> ActiveSection;

	/**
	 * A section scrolled to, or navigated into, stays active until something else moves the content: it may be too
	 * short to reach the reading line, or focus may be in it while the line is elsewhere.
	 */
	TWeakObjectPtr<UPrismSection> PinnedSection;
	float PinnedOffset = 0.f;

	/** While the active section follows the pointer: where the pointer is on screen, unset once something else chose. */
	TOptional<FVector2f> PointerPosition;

	/** Scroll To Section called before the box was laid out. */
	TWeakObjectPtr<UPrismSection> PendingSection;
	bool bPendingAnimate = false;

	bool bScrollingToSection = false;
	TWeakObjectPtr<UPrismSection> ScrollTarget;
	float ScrollFrom = 0.f;
	float ScrollTo = 0.f;
	float ScrollElapsed = 0.f;
	/** The offset this widget asked for last: any other means someone else moved the content. */
	float ScrollLastSet = 0.f;
	FPrismResolvedTransition ScrollMotion;
	TWeakPtr<FActiveTimerHandle> ScrollTimer;

	FPrismActiveSectionChangedNative ActiveSectionChangedNative;
	FSimpleMulticastDelegate SectionsChangedNative;
};
