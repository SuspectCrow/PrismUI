#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SPanel.h"

DECLARE_DELEGATE_OneParam(FPrismOnCarouselPageClicked, int32 /*Page*/);

/** Where the pages of a carousel go, resolved to plain values. */
struct FPrismCarouselLayout
{
	/** How much of the page on each side shows. 0: the active page takes the whole width. */
	float Peek = 0.f;
	float Spacing = 0.f;
	float NeighborOpacity = 1.f;
	float NeighborScale = 1.f;
	/** The last page is followed by the first. */
	bool bWrap = false;

	bool operator==(const FPrismCarouselLayout&) const = default;
};

/**
 * The strip of pages of a Prism Carousel. Where it stands is one number, the position: 1.5 is half way between the
 * second and the third page. Turning to a page moves that number there from wherever it is, so a turn that comes
 * during another one is never lost.
 *
 * Every page has the same size. Pages out of sight are not laid out or drawn, and only the active page takes the
 * pointer and the focus; a click on a page beside it asks for that page.
 */
class SPrismCarouselPages : public SPanel
{
public:
	SLATE_BEGIN_ARGS(SPrismCarouselPages)
	{
	}
		SLATE_EVENT(FPrismOnCarouselPageClicked, OnPageClicked)
	SLATE_END_ARGS()

	SPrismCarouselPages();
	void Construct(const FArguments& InArgs);

	void InsertPage(const TSharedRef<SWidget>& Page, int32 Index);
	void RemovePage(int32 Index);
	int32 GetNumPages() const { return Pages.Num(); }

	void SetLayout(const FPrismCarouselLayout& InLayout);
	const FPrismCarouselLayout& GetLayout() const { return Layout; }

	/**
	 * Turns to a page. Direction 1 goes forward and -1 back, past the end when the pages wrap; 0 takes the shorter way.
	 * An instant transition jumps.
	 */
	void SetActivePage(int32 Page, int32 Direction = 0, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());
	int32 GetActivePage() const { return ActivePage; }

	/** What holds the active page. Null without pages. */
	TSharedPtr<SWidget> GetActiveHolder() const;

	float GetPosition() const { return Position; }
	bool IsMoving() const { return bMoving; }

	/** Whether it was ever on screen. What nobody has seen yet has nothing to move from. */
	bool HasBeenPainted() const { return bPainted; }

	/** Moves the pages on. The carousel's timer calls this; tests may call it directly. */
	void Advance(float DeltaTime);

	/** How many pages a page is away from the position: below 0 on its left. With wrapping, the shorter way round. */
	static float GetOffset(int32 Page, float Position, int32 NumPages, bool bWrap);

	//~ SWidget
	virtual void OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FChildren* GetChildren() override { return &Pages; }
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** The room on each side of the active page. */
	float GetSideRoom(float Width) const;
	FGeometry MakePageGeometry(const FGeometry& AllottedGeometry, float Offset) const;
	float GetOffset(int32 Page) const { return GetOffset(Page, Position, Pages.Num(), Layout.bWrap); }

	/** Only the active page takes clicks and focus. */
	void UpdateHolders();

	TSlotlessChildren<SWidget> Pages;
	FPrismCarouselLayout Layout;
	FPrismOnCarouselPageClicked OnPageClicked;

	int32 ActivePage = 0;
	float Position = 0.f;
	float StartPosition = 0.f;
	/** Where the move ends. Past the first or the last page while it wraps. */
	float TargetPosition = 0.f;
	float Elapsed = 0.f;
	bool bMoving = false;
	mutable bool bPainted = false;
	FPrismResolvedTransition Transition;
};
