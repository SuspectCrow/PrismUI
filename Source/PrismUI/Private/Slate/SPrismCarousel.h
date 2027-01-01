#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Slate/SPrismCarouselPages.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SOverlay.h"

class FActiveTimerHandle;
class SPrismCarouselArrow;
class SPrismCarouselDots;
class SPrismShape;
class UPrismTheme;
struct FPrismCarouselLook;

/** Someone wants another page: the player, or the time when Auto-advance is on. */
DECLARE_DELEGATE_ThreeParams(FPrismOnCarouselTurn, int32 /*Page*/, int32 /*Direction*/, bool /*bByPlayer*/);
DECLARE_DELEGATE_RetVal(bool, FPrismCanCarouselAdvance);

/** What a Prism Carousel does, resolved to plain values. */
struct FPrismCarouselBehavior
{
	float Peek = 0.f;
	bool bWrap = false;
	bool bShowArrows = true;
	bool bShowDots = true;
	/** Seconds a page stays before the next one comes. 0: pages change only when asked. */
	float AdvanceSeconds = 0.f;
};

/**
 * The Slate side of UPrismCarousel: the strip of pages, the arrows, the dots, the focus and the time.
 *
 * It asks for pages and never turns one by itself: OnTurn tells the owner, which answers with SetActivePage.
 * A timer runs only while pages move or Auto-advance counts. Slate runs it only for what is on screen, so a hidden
 * carousel waits by itself.
 */
class SPrismCarousel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismCarousel)
	{
	}
		SLATE_EVENT(FPrismOnCarouselTurn, OnTurn)
		/** Asked while Auto-advance counts: false makes it wait, for a screen that is not in front. */
		SLATE_EVENT(FPrismCanCarouselAdvance, CanAdvance)
		/** What is hovered, pressed, focused or has no page on its side changed: the owner should call SetLook. */
		SLATE_EVENT(FSimpleDelegate, OnStatesChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Adds a page. NewActivePage is the active one afterwards: the same page as before, now with another number. */
	void InsertPage(const TSharedRef<SWidget>& Page, int32 Index, int32 NewActivePage);
	/** Removes a page. NewActivePage is the active one afterwards; it gets the focus the removed page had. */
	void RemovePage(int32 Index, int32 NewActivePage);

	/** The look for the states now. Keeps nothing of it, so the owner calls it again when a state, the look or the theme changes. */
	void SetLook(const FPrismCarouselLook& Look, const FPrismCarouselBehavior& InBehavior, const UPrismTheme* Theme, bool bFocusVisible, bool bAnimate);

	/** Shows a page. Focus inside the page before goes to the new one, with the cause it came for. */
	void SetActivePage(int32 Page, int32 Direction, bool bAnimate);

	/** Auto-advance stops until this is called again with false. */
	void SetAdvanceStopped(bool bStopped);
	bool IsAdvancing() const;

	/** Moves pages and the clock on. The timer calls this; tests may call it directly. */
	void AdvanceTime(float DeltaTime);

	const TSharedPtr<SPrismCarouselPages>& GetPages() const { return Pages; }
	const TSharedPtr<SPrismCarouselDots>& GetDots() const { return Dots; }
	const TSharedPtr<SPrismCarouselArrow>& GetArrow(bool bNext) const { return bNext ? NextArrow : PreviousArrow; }

	//~ SWidget
	virtual bool SupportsKeyboardFocus() const override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent) override;

private:
	struct FFocusedUser
	{
		uint32 Index = 0;
		EFocusCause Cause = EFocusCause::SetDirectly;
	};
	using FFocusedUsers = TArray<FFocusedUser, TInlineAllocator<1>>;

	/** Who has the focus on the active page or on the carousel itself, and what it came for. */
	FFocusedUsers FindFocusedUsers() const;
	/** Gives them the focus of the page that is active now, for the same cause, so a ring stays shown or hidden. */
	void MoveFocus(const FFocusedUsers& Users, bool bFromEnd);

	/** A page one step away, or -1 when there is none. */
	int32 GetStep(int32 Direction) const;
	void RequestStep(int32 Direction, bool bByPlayer);
	void HandlePageAsked(int32 Page);

	/** Nothing is left to go to inside the page: turns it. Returns what gets the focus. */
	TSharedPtr<SWidget> HandleEdge(EUINavigation Navigation);

	/** What takes the focus in the active page: the first thing, or the last when it is entered from behind. */
	TSharedRef<SWidget> GetFocusTarget(bool bFromEnd);

	/** The pointer is over the carousel, the focus is inside, or the owner says so. */
	bool IsAdvanceWaiting() const;

	void RefreshDots();
	void UpdateTimer();
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);

	TSharedPtr<SPrismCarouselPages> Pages;
	TSharedPtr<SPrismCarouselArrow> PreviousArrow;
	TSharedPtr<SPrismCarouselArrow> NextArrow;
	TSharedPtr<SPrismCarouselDots> Dots;
	TSharedPtr<SPrismShape> Frame;
	SOverlay::FOverlaySlot* PreviousSlot = nullptr;
	SOverlay::FOverlaySlot* NextSlot = nullptr;
	SVerticalBox::FSlot* DotsSlot = nullptr;

	FPrismOnCarouselTurn OnTurn;
	FPrismCanCarouselAdvance CanAdvance;
	FSimpleDelegate OnStatesChanged;

	FPrismCarouselBehavior Behavior;
	FPrismResolvedTransition PageTransition;
	float AdvanceElapsed = 0.f;
	bool bAdvanceStopped = false;
	/** The engine gives the focus after an edge, so that it counts as navigation. */
	bool bTurningAtEdge = false;
	TWeakPtr<FActiveTimerHandle> Timer;
};
