#include "Slate/SPrismCarouselPages.h"

#include "Layout/ArrangedChildren.h"
#include "Rendering/DrawElements.h"
#include "Widgets/Layout/SBox.h"

namespace PrismCarouselPagesPrivate
{
	/** The cut is at the sides only: above and below there is this much room for shadows and focus rings. */
	constexpr float CutRoom = 48.f;

	/** A page beside the active one never takes more than this share of the width. */
	constexpr float MaxPeekShare = 0.33f;

	/** From this far away a page beside the active one has its full fade and size change. */
	constexpr float FullyBeside = 1.f;
}

SPrismCarouselPages::SPrismCarouselPages()
	: Pages(this)
{
	SetCanTick(false);
}

void SPrismCarouselPages::Construct(const FArguments& InArgs)
{
	OnPageClicked = InArgs._OnPageClicked;
}

void SPrismCarouselPages::InsertPage(const TSharedRef<SWidget>& Page, int32 Index)
{
	Pages.Insert(SNew(SBox) [ Page ], FMath::Clamp(Index, 0, Pages.Num()));
	UpdateHolders();
	Invalidate(EInvalidateWidgetReason::ChildOrder);
}

void SPrismCarouselPages::RemovePage(int32 Index)
{
	if (Index >= 0 && Index < Pages.Num())
	{
		Pages.RemoveAt(Index);
		UpdateHolders();
		Invalidate(EInvalidateWidgetReason::ChildOrder);
	}
}

void SPrismCarouselPages::SetLayout(const FPrismCarouselLayout& InLayout)
{
	if (Layout == InLayout)
	{
		return;
	}
	Layout = InLayout;
	Layout.Peek = FMath::Max(Layout.Peek, 0.f);
	Layout.Spacing = FMath::Max(Layout.Spacing, 0.f);
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismCarouselPages::UpdateHolders()
{
	for (int32 Index = 0; Index < Pages.Num(); ++Index)
	{
		Pages[Index]->SetVisibility(Index == ActivePage ? EVisibility::SelfHitTestInvisible : EVisibility::HitTestInvisible);
	}
}

TSharedPtr<SWidget> SPrismCarouselPages::GetActiveHolder() const
{
	return ActivePage >= 0 && ActivePage < Pages.Num() ? Pages[ActivePage].ToSharedPtr() : nullptr;
}

void SPrismCarouselPages::SetActivePage(int32 Page, int32 Direction, const FPrismResolvedTransition& InTransition)
{
	const int32 Num = Pages.Num();
	const int32 Previous = ActivePage;
	ActivePage = FMath::Clamp(Page, 0, FMath::Max(Num - 1, 0));
	UpdateHolders();

	if (InTransition.IsInstant() || Num < 2)
	{
		bMoving = false;
		Position = TargetPosition = static_cast<float>(ActivePage);
	}
	else if (ActivePage != Previous || Position != TargetPosition)
	{
		// From where the last move was to end, not from where it is now: two quick steps are two pages.
		int32 Distance = ActivePage - Previous;
		if (Layout.bWrap)
		{
			if (Direction == 0 && FMath::Abs(Distance) * 2 > Num)
			{
				Distance -= FMath::Sign(Distance) * Num;
			}
			else if (Distance * Direction < 0)
			{
				Distance += Direction * Num;
			}
		}
		if (Distance != 0)
		{
			TargetPosition += static_cast<float>(Distance);
			StartPosition = Position;
			Transition = InTransition;
			Elapsed = 0.f;
			bMoving = true;
		}
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismCarouselPages::Advance(float DeltaTime)
{
	if (!bMoving)
	{
		return;
	}
	Elapsed += FMath::Max(DeltaTime, 0.f);
	if (Transition.IsFinished(Elapsed))
	{
		bMoving = false;
		Position = TargetPosition = static_cast<float>(ActivePage);
	}
	else
	{
		Position = FMath::Lerp(StartPosition, TargetPosition, Transition.Evaluate(Elapsed));
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

float SPrismCarouselPages::GetOffset(int32 Page, float Position, int32 NumPages, bool bWrap)
{
	const float Offset = static_cast<float>(Page) - Position;
	if (!bWrap || NumPages < 2)
	{
		return Offset;
	}
	// Into (-half, half]: with two pages the other one waits on the right.
	const float Count = static_cast<float>(NumPages);
	return Offset - Count * FMath::CeilToFloat(Offset / Count - 0.5f);
}

float SPrismCarouselPages::GetSideRoom(float Width) const
{
	return Layout.Peek > 0.f ? FMath::Min(Layout.Peek, Width * PrismCarouselPagesPrivate::MaxPeekShare) + Layout.Spacing : 0.f;
}

FGeometry SPrismCarouselPages::MakePageGeometry(const FGeometry& AllottedGeometry, float Offset) const
{
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	const float Side = GetSideRoom(Size.X);
	const FVector2f PageSize(FMath::Max(Size.X - 2.f * Side, 0.f), Size.Y);
	const float Beside = FMath::Min(FMath::Abs(Offset), PrismCarouselPagesPrivate::FullyBeside);
	// Without a peek a page that leaves keeps its size: it is not one that stays beside the other.
	const float Scale = Layout.Peek > 0.f ? FMath::Lerp(1.f, Layout.NeighborScale, Beside) : 1.f;
	return AllottedGeometry.MakeChild(PageSize, FSlateLayoutTransform(FVector2f(Side + Offset * (PageSize.X + Layout.Spacing), 0.f)), FSlateRenderTransform(Scale), FVector2f(0.5f, 0.5f));
}

void SPrismCarouselPages::OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const
{
	const float Width = AllottedGeometry.GetLocalSize().X;
	const float Step = Width - 2.f * GetSideRoom(Width) + Layout.Spacing;
	for (int32 Index = 0; Index < Pages.Num(); ++Index)
	{
		const float Left = GetSideRoom(Width) + GetOffset(Index) * Step;
		if (Index != ActivePage && Left < Width && Left + Step - Layout.Spacing > 0.f)
		{
			ArrangedChildren.AddWidget(FArrangedWidget(Pages[Index], MakePageGeometry(AllottedGeometry, GetOffset(Index))));
		}
	}
	// The active page is last, so it is on top, and always there: it may get the focus before it is in sight.
	if (ActivePage < Pages.Num())
	{
		ArrangedChildren.AddWidget(FArrangedWidget(Pages[ActivePage], MakePageGeometry(AllottedGeometry, GetOffset(ActivePage))));
	}
}

FVector2D SPrismCarouselPages::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	// The largest page, whichever is active: what is around the carousel stays where it is when a page is turned.
	FVector2D Largest = FVector2D::ZeroVector;
	for (int32 Index = 0; Index < Pages.Num(); ++Index)
	{
		Largest = FVector2D::Max(Largest, FVector2D(Pages[Index]->GetDesiredSize()));
	}
	if (Layout.Peek > 0.f)
	{
		Largest.X += 2.f * (Layout.Peek + Layout.Spacing);
	}
	return Largest;
}

int32 SPrismCarouselPages::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	bPainted = true;
	FArrangedChildren Arranged(EVisibility::Visible);
	ArrangeChildren(AllottedGeometry, Arranged);

	// A page alone and at rest is not cut, so its shadow and its focus rings are whole.
	const bool bCut = bMoving || Layout.Peek > 0.f;
	const float Room = PrismCarouselPagesPrivate::CutRoom;
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	const FGeometry Cut = AllottedGeometry.MakeChild(FVector2f(Size.X, Size.Y + 2.f * Room), FSlateLayoutTransform(FVector2f(0.f, -Room)));
	FSlateRect Culling = MyCullingRect;
	if (bCut)
	{
		OutDrawElements.PushClip(FSlateClippingZone(Cut));
		// The smaller culling rectangle also keeps the pointer off what is cut away.
		Culling = MyCullingRect.IntersectionWith(Cut.GetLayoutBoundingRect());
	}

	const bool bEnabled = ShouldBeEnabled(bParentEnabled);
	int32 MaxLayer = LayerId;
	for (int32 Index = 0; Index < Arranged.Num(); ++Index)
	{
		const FArrangedWidget& Child = Arranged[Index];
		if (IsChildWidgetCulled(Culling, Child))
		{
			continue;
		}
		FWidgetStyle Style(InWidgetStyle);
		if (Layout.Peek > 0.f)
		{
			int32 Page = 0;
			while (Page < Pages.Num() - 1 && Pages[Page] != Child.Widget)
			{
				++Page;
			}
			Style.BlendOpacity(FMath::Lerp(1.f, Layout.NeighborOpacity, FMath::Min(FMath::Abs(GetOffset(Page)), PrismCarouselPagesPrivate::FullyBeside)));
		}
		MaxLayer = FMath::Max(MaxLayer, Child.Widget->Paint(Args.WithNewParent(this), Child.Geometry, Culling, OutDrawElements, MaxLayer + 1, Style, bEnabled));
	}
	if (bCut)
	{
		OutDrawElements.PopClip();
	}
	return MaxLayer;
}

FReply SPrismCarouselPages::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	for (int32 Index = 0; Index < Pages.Num(); ++Index)
	{
		if (Index != ActivePage && MakePageGeometry(MyGeometry, GetOffset(Index)).IsUnderLocation(MouseEvent.GetScreenSpacePosition()))
		{
			OnPageClicked.ExecuteIfBound(Index);
			return FReply::Handled();
		}
	}
	return FReply::Unhandled();
}

FReply SPrismCarouselPages::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// The second of two quick clicks is a click too.
	return OnMouseButtonDown(MyGeometry, MouseEvent);
}
