#pragma once

#include "CoreMinimal.h"
#include "Widgets/Layout/SScrollBox.h"

class SSpacer;

/** Where a focusable widget is laid out in a scroll box: its edges along the scroll and its middle across it. */
struct FPrismNavigationSpan
{
	float Start = 0.f;
	float End = 0.f;
	float Cross = 0.f;
};

namespace PrismScrollNavigation
{
	/** How far apart two edges may be and still count as level: layout rounds to fractions of a unit. */
	inline constexpr float EdgeTolerance = 1.f;

	/**
	 * The widget to move to from From, Step 1 on along the scroll or -1 back: of those past From's edge, the nearest
	 * row, and in it the one most in line with From. INDEX_NONE when nothing is past it.
	 */
	int32 PickNext(TConstArrayView<FPrismNavigationSpan> Spans, int32 From, int32 Step);
}

/** Called after each tick of the scroll box, with its geometry: its content has moved to where it is drawn this frame. */
DECLARE_DELEGATE_OneParam(FPrismOnScrollBoxTicked, const FGeometry& /*AllottedGeometry*/);

/** Keyboard or gamepad navigation moved focus to a widget inside the scroll box; the path ends at that widget. */
DECLARE_DELEGATE_OneParam(FPrismOnFocusNavigatedInside, const FWidgetPath& /*NewFocusPath*/);

/** The mouse pointer moved over the content, or turned the wheel there (position on screen), or left the box (unset). */
DECLARE_DELEGATE_OneParam(FPrismOnPointerOverContent, const TOptional<FVector2f>& /*ScreenPosition*/);

/**
 * The engine's scroll box with what Prism Scroll Box's sections need from inside it: where the content really is while
 * it animates, a way to move it without the engine's own smoothing on top of Prism's, and a call after each of its
 * ticks. Keyboard and gamepad navigation finds the nearest widget in the direction pressed, inside the box's slots too. The engine already ticks a scroll box every frame, so following the scroll costs no
 * tick of its own.
 */
class SPrismScrollBox : public SScrollBox
{
public:
	void Construct(const SScrollBox::FArguments& InArgs);

	/** Where the content is drawn now, in Slate units from its start: behind the wanted offset while a scroll animates. */
	float GetPhysicalOffset() const;

	/**
	 * Drops an offset past the end, left from when the content was longer. The engine keeps it (so the view returns when
	 * the content grows back) and draws the end, but it also scrolls on from it: called before a scroll by the player,
	 * whose first turns of the wheel would go to catching up otherwise.
	 */
	void StartFromWhatIsShown();

	/** Moves the content to the offset on the next tick, without the engine's wheel-scroll smoothing. */
	void SetOffsetWithoutSmoothing(float NewOffset);

	void SetOnTicked(const FPrismOnScrollBoxTicked& InOnTicked) { OnTicked = InOnTicked; }

	void SetOnPointerOverContent(const FPrismOnPointerOverContent& InOnPointerOverContent) { OnPointerOverContent = InOnPointerOverContent; }

	void SetOnFocusNavigatedInside(const FPrismOnFocusNavigatedInside& InOnFocusNavigatedInside) { OnFocusNavigatedInside = InOnFocusNavigatedInside; }

	/**
	 * Empty space after the content, in Slate units along the scroll; 0 removes it. It is a slot of the box's own, not
	 * one of the UMG slots, and stays the last one (see KeepEndSpaceLast).
	 */
	void SetEndSpace(float Space);

	/** The end space as the content was last laid out with it: the content's length includes this much of it. */
	float GetLaidOutEndSpace() const;

	/** Moves the end space back behind the slots, after one was added. */
	void KeepEndSpaceLast();

	/** The length of the view the content scrolls in, in Slate units along the scroll. */
	float GetViewLength() const;

	/** Where the widgets are laid out inside the box, found the way the engine finds a widget to scroll into view. */
	void FindDescendantGeometries(const FGeometry& MyGeometry, const TSet<TSharedRef<SWidget>>& WidgetsToFind, TMap<TSharedRef<SWidget>, FArrangedWidget>& OutResult) const
	{
		FindChildGeometries(MyGeometry, WidgetsToFind, OutResult);
	}

	//~ SWidget
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual FNavigationReply OnNavigation(const FGeometry& MyGeometry, const FNavigationEvent& InNavigationEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual void OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;

private:
	/** 1 for the way the content scrolls on (down or right), -1 for back, 0 across the scroll. */
	int32 GetStepAlongScroll(EUINavigation Direction) const;

	/**
	 * The focusable widget in the content nearest past the focused one in the direction of Step, in its row the one
	 * most in line with it; null when there is none. bOutFocusInside tells whether the focus was in the content at all.
	 */
	TSharedPtr<SWidget> FindNextAlongScroll(const FGeometry& MyGeometry, int32 UserIndex, int32 Step, bool& bOutFocusInside) const;

	FPrismOnScrollBoxTicked OnTicked;
	FPrismOnFocusNavigatedInside OnFocusNavigatedInside;
	FPrismOnPointerOverContent OnPointerOverContent;
	/** Where the pointer was told of last: Slate repeats a pointer that rests as a move. */
	TOptional<FVector2f> LastPointerPosition;
	TSharedPtr<SSpacer> EndSpacer;
	float EndSpace = 0.f;
};
