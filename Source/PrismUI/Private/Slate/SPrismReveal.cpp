#include "Slate/SPrismReveal.h"

#include "Layout/ArrangedChildren.h"
#include "Layout/LayoutUtils.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SNullWidget.h"

namespace PrismRevealPrivate
{
	/** The cut is along the bottom only: at the sides there is this much room for shadows and focus rings. */
	constexpr float SideRoom = 48.f;
}

void SPrismReveal::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	Amount = TargetAmount = InArgs._Open ? 1.f : 0.f;
	ChildSlot[SNullWidget::NullWidget];
}

SPrismReveal::~SPrismReveal()
{
	StopTicker();
}

void SPrismReveal::SetContent(const TSharedRef<SWidget>& InContent)
{
	ChildSlot[InContent];
}

void SPrismReveal::SetContentPadding(const FMargin& InPadding)
{
	ChildSlot.Padding(InPadding);
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismReveal::SetOpen(bool bInOpen, const FPrismResolvedTransition& InTransition)
{
	const float NewTarget = bInOpen ? 1.f : 0.f;
	const bool bJump = InTransition.IsInstant();
	if (NewTarget == TargetAmount && (!bAnimating || !bJump))
	{
		return;
	}
	TargetAmount = NewTarget;
	if (bJump)
	{
		Amount = TargetAmount;
		bAnimating = false;
		StopTicker();
	}
	else
	{
		// Start from what is shown now, so a quick double click does not jump.
		StartAmount = Amount;
		Transition = InTransition;
		Elapsed = 0.f;
		bAnimating = true;
		if (!Ticker.IsValid())
		{
			Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &SPrismReveal::HandleTicker));
		}
	}
	Invalidate(EInvalidateWidgetReason::Layout);
}

void SPrismReveal::AdvanceTime(float DeltaTime)
{
	if (!bAnimating)
	{
		return;
	}
	Elapsed += FMath::Max(DeltaTime, 0.f);
	if (Transition.IsFinished(Elapsed))
	{
		Amount = TargetAmount;
		bAnimating = false;
	}
	else
	{
		// An easing that overshoots may open a little too far and come back; there is nothing less than closed.
		Amount = FMath::Max(FMath::Lerp(StartAmount, TargetAmount, Transition.Evaluate(Elapsed)), 0.f);
	}
	Invalidate(EInvalidateWidgetReason::Layout);
}

bool SPrismReveal::HandleTicker(float DeltaTime)
{
	AdvanceTime(DeltaTime);
	if (bAnimating)
	{
		return true;
	}
	Ticker.Reset();
	return false;
}

void SPrismReveal::StopTicker()
{
	if (Ticker.IsValid())
	{
		FTSTicker::RemoveTicker(Ticker);
		Ticker.Reset();
	}
}

FVector2D SPrismReveal::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	// The width stays the content's own, so opening and closing moves things in one direction only.
	const FVector2D Full = SCompoundWidget::ComputeDesiredSize(LayoutScaleMultiplier);
	return FVector2D(Full.X, Full.Y * Amount);
}

void SPrismReveal::OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const
{
	if (IsWhole())
	{
		SCompoundWidget::OnArrangeChildren(AllottedGeometry, ArrangedChildren);
		return;
	}
	if (Amount <= 0.f)
	{
		return;
	}
	const FVector2f Allotted = AllottedGeometry.GetLocalSize();
	const float FullHeight = static_cast<float>(SCompoundWidget::ComputeDesiredSize(AllottedGeometry.Scale).Y);
	const FGeometry Full = AllottedGeometry.MakeChild(FVector2f(Allotted.X, FMath::Max(Allotted.Y, FullHeight)), FSlateLayoutTransform());
	SCompoundWidget::OnArrangeChildren(Full, ArrangedChildren);
}

int32 SPrismReveal::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	bPainted = true;
	if (IsWhole())
	{
		return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	}
	if (Amount <= 0.f)
	{
		return LayerId;
	}
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	const float SideRoom = PrismRevealPrivate::SideRoom;
	const FGeometry Cut = AllottedGeometry.MakeChild(FVector2f(Size.X + 2.f * SideRoom, Size.Y), FSlateLayoutTransform(FVector2f(-SideRoom, 0.f)));
	OutDrawElements.PushClip(FSlateClippingZone(Cut));
	// The smaller culling rectangle also keeps the pointer off what is cut away.
	const FSlateRect Culling = MyCullingRect.IntersectionWith(Cut.GetLayoutBoundingRect());
	const int32 MaxLayer = SCompoundWidget::OnPaint(Args, AllottedGeometry, Culling, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
	OutDrawElements.PopClip();
	return MaxLayer;
}
