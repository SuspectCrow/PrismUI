#include "Slate/SPrismScrollFrame.h"

#include "Layout/Geometry.h"
#include "Layout/WidgetPath.h"
#include "Slate/SPrismScrollBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"

namespace PrismScrollFramePrivate
{
	/** Paints the part of the edges' fade that belongs behind the content. */
	class SBehind : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SBehind) {}
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<SPrismScrollEdges>& InEdges)
		{
			Edges = InEdges;
			SetVisibility(EVisibility::HitTestInvisible);
			SetCanTick(false);
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
		{
			if (const TSharedPtr<SPrismScrollEdges> Pinned = Edges.Pin())
			{
				Pinned->PaintBehind(AllottedGeometry, MyCullingRect, OutDrawElements, LayerId);
			}
			return LayerId;
		}

	protected:
		virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override { return FVector2D::ZeroVector; }

	private:
		TWeakPtr<SPrismScrollEdges> Edges;
	};

	/** What the widget being painted is clipped to, in the window's pixels. */
	FSlateRect GetClip(const FSlateWindowElementList& DrawElements, const FSlateRect& CullingRect)
	{
		const TOptional<FSlateClippingState> State = DrawElements.GetClippingState();
		if (!State.IsSet())
		{
			return CullingRect;
		}
		const FSlateRect Bounds = State->ScissorRect.IsSet() ? State->ScissorRect->GetBoundingBox() : State->StencilQuads.Num() > 0 ? State->StencilQuads.Last().GetBoundingBox() : CullingRect;
		return Bounds.IntersectionWith(CullingRect);
	}
}

void SPrismScrollEdges::Construct(const FArguments& InArgs)
{
	ScrollBar = InArgs._ScrollBar;
	SetVisibility(EVisibility::HitTestInvisible);
	SetCanTick(false);
}

void SPrismScrollEdges::SetEdges(bool bInEnabled, const FPrismShapeDesc& InStart, const FPrismShapeDesc& InEnd, float InSize, EOrientation InOrientation)
{
	bEnabled = bInEnabled;
	Size = FMath::Max(InSize, 0.f);
	Orientation = InOrientation;
	StartPainter.SetShape(InStart);
	EndPainter.SetShape(InEnd);
	InvalidateStrips();
}

void SPrismScrollEdges::SetFade(bool bInFade)
{
	if (bFade != bInFade)
	{
		bFade = bInFade;
		InvalidateStrips();
	}
}

void SPrismScrollEdges::InvalidateStrips()
{
	Invalidate(EInvalidateWidgetReason::Paint);
	if (const TSharedPtr<SWidget> Pinned = Behind.Pin())
	{
		Pinned->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

TSharedRef<SWidget> SPrismScrollEdges::MakeBehind()
{
	const TSharedRef<SWidget> Result = SNew(PrismScrollFramePrivate::SBehind, SharedThis(this));
	Behind = Result;
	return Result;
}

bool SPrismScrollEdges::ComputeStrips(const FGeometry& AllottedGeometry, FStrips& Out) const
{
	const TSharedPtr<SPrismScrollBar> Bar = ScrollBar.Pin();
	if (!bEnabled || Size <= 0.f || !Bar.IsValid())
	{
		return false;
	}
	const bool bVertical = Orientation == Orient_Vertical;
	const FVector2f ViewSize = AllottedGeometry.GetLocalSize();
	const float ViewLength = bVertical ? ViewSize.Y : ViewSize.X;
	ComputeOpacities(Bar->DistanceFromTop(), Bar->DistanceFromBottom(), Bar->ThumbSizeFraction(), ViewLength, Size, Out.StartOpacity, Out.EndOpacity);

	// A view shorter than two strips shares itself between them.
	const float Depth = FMath::Min(Size, ViewLength * 0.5f);
	Out.Size = bVertical ? FVector2f(ViewSize.X, Depth) : FVector2f(Depth, ViewSize.Y);
	Out.EndPosition = bVertical ? FVector2f(0.f, ViewSize.Y - Depth) : FVector2f(ViewSize.X - Depth, 0.f);
	return Out.StartOpacity > 0.f || Out.EndOpacity > 0.f;
}

FPrismEdgeFade::FStrip SPrismScrollEdges::MakeFadeStrip(const FGeometry& AllottedGeometry, const FStrips& Strips, bool bEnd, const FSlateRect& Clip) const
{
	const bool bVertical = Orientation == Orient_Vertical;
	const FVector2f Near = bEnd ? Strips.EndPosition : FVector2f::ZeroVector;
	const FVector2f Along = bVertical ? FVector2f(Strips.Size.X, 0.f) : FVector2f(0.f, Strips.Size.Y);
	const FVector2f Across = bVertical ? FVector2f(0.f, Strips.Size.Y) : FVector2f(Strips.Size.X, 0.f);
	const FVector2f Outer = bEnd ? Near + Across : Near;
	const FVector2f Inner = bEnd ? Near : Near + Across;

	const FSlateRenderTransform& Transform = AllottedGeometry.GetAccumulatedRenderTransform();
	FPrismEdgeFade::FStrip Strip;
	Strip.OuterStart = Transform.TransformPoint(Outer);
	Strip.OuterEnd = Transform.TransformPoint(Outer + Along);
	Strip.InnerStart = Transform.TransformPoint(Inner);
	Strip.InnerEnd = Transform.TransformPoint(Inner + Along);
	Strip.Strength = bEnd ? Strips.EndOpacity : Strips.StartOpacity;
	Strip.Clip = Clip;
	return Strip;
}

void SPrismScrollEdges::PaintBehind(const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	FStrips Strips;
	if (!bFade || !ComputeStrips(AllottedGeometry, Strips))
	{
		return;
	}
	const FSlateRect Clip = PrismScrollFramePrivate::GetClip(OutDrawElements, MyCullingRect);
	if (Strips.StartOpacity > 0.f)
	{
		StartFade.PaintBehind(OutDrawElements, LayerId, MakeFadeStrip(AllottedGeometry, Strips, /*bEnd*/ false, Clip));
	}
	if (Strips.EndOpacity > 0.f)
	{
		EndFade.PaintBehind(OutDrawElements, LayerId, MakeFadeStrip(AllottedGeometry, Strips, /*bEnd*/ true, Clip));
	}
}

void SPrismScrollEdges::ComputeOpacities(float DistanceFromStart, float DistanceFromEnd, float ThumbSizeFraction, float ViewLength, float InSize, float& OutStart, float& OutEnd)
{
	OutStart = 0.f;
	OutEnd = 0.f;
	if (InSize <= 0.f || ViewLength <= 0.f || ThumbSizeFraction <= 0.f || ThumbSizeFraction >= 1.f - KINDA_SMALL_NUMBER)
	{
		return;
	}
	// The bar's fractions are shares of the whole content; the view is ThumbSizeFraction of it.
	const float ContentLength = ViewLength / ThumbSizeFraction;
	OutStart = FMath::Clamp(DistanceFromStart * ContentLength / InSize, 0.f, 1.f);
	OutEnd = FMath::Clamp(DistanceFromEnd * ContentLength / InSize, 0.f, 1.f);
}

int32 SPrismScrollEdges::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	FStrips Strips;
	if (!ComputeStrips(AllottedGeometry, Strips))
	{
		return LayerId;
	}
	if (bFade)
	{
		const FSlateRect Clip = PrismScrollFramePrivate::GetClip(OutDrawElements, MyCullingRect);
		if (Strips.StartOpacity > 0.f)
		{
			StartFade.PaintOver(OutDrawElements, LayerId, MakeFadeStrip(AllottedGeometry, Strips, /*bEnd*/ false, Clip));
		}
		if (Strips.EndOpacity > 0.f)
		{
			EndFade.PaintOver(OutDrawElements, LayerId, MakeFadeStrip(AllottedGeometry, Strips, /*bEnd*/ true, Clip));
		}
		return LayerId;
	}
	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();

	int32 Layer = LayerId;
	if (Strips.StartOpacity > 0.f)
	{
		Layer = StartPainter.Paint(OutDrawElements, Layer, AllottedGeometry.MakeChild(Strips.Size, FSlateLayoutTransform()), Tint.CopyWithNewOpacity(Tint.A * Strips.StartOpacity), ESlateDrawEffect::None);
	}
	if (Strips.EndOpacity > 0.f)
	{
		Layer = EndPainter.Paint(OutDrawElements, Layer, AllottedGeometry.MakeChild(Strips.Size, FSlateLayoutTransform(Strips.EndPosition)), Tint.CopyWithNewOpacity(Tint.A * Strips.EndOpacity), ESlateDrawEffect::None);
	}
	return Layer;
}

void SPrismScrollFrame::Construct(const FArguments& InArgs)
{
	Content = InArgs._Content;
	ScrollBar = InArgs._ScrollBar;
	OnScrollBy = InArgs._OnScrollBy;
	check(Content.IsValid() && ScrollBar.IsValid());
	Edges = SNew(SPrismScrollEdges).ScrollBar(ScrollBar);
	BehindContent = Edges->MakeBehind();

	// The strips follow every scroll, animated ones included.
	ScrollBar->SetOnStateChanged(FSimpleDelegate::CreateSPLambda(Edges.ToSharedRef(), [WeakEdges = Edges.ToWeakPtr()]()
	{
		if (const TSharedPtr<SPrismScrollEdges> Pinned = WeakEdges.Pin())
		{
			Pinned->InvalidateStrips();
		}
	}));
	RebuildLayout();
}

namespace PrismScrollFramePrivate
{
	/** Below this tilt a stick at rest, or a worn one, does not scroll. The engine's scroll box uses the same. */
	constexpr float StickDeadZone = 0.2f;
}

float SPrismScrollFrame::ApplyDeadZone(float Value)
{
	const float Beyond = FMath::Abs(Value) - PrismScrollFramePrivate::StickDeadZone;
	if (Beyond <= 0.f)
	{
		return 0.f;
	}
	return FMath::Sign(Value) * FMath::Min(Beyond / (1.f - PrismScrollFramePrivate::StickDeadZone), 1.f);
}

void SPrismScrollFrame::SetRightStick(bool bInEnabled, float InSpeed)
{
	bRightStick = bInEnabled;
	StickSpeed = FMath::Max(InSpeed, 0.f);
	if (!bRightStick)
	{
		StopStick();
	}
}

FReply SPrismScrollFrame::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent)
{
	const FKey Axis = Orientation == Orient_Vertical ? EKeys::Gamepad_RightY : EKeys::Gamepad_RightX;
	if (!bRightStick || InAnalogInputEvent.GetKey() != Axis)
	{
		return SCompoundWidget::OnAnalogValueChanged(MyGeometry, InAnalogInputEvent);
	}
	// Kept until the next event: a stick held still may not send one every frame.
	StickTilt = ApplyDeadZone(InAnalogInputEvent.GetAnalogValue());
	if (StickTilt == 0.f)
	{
		StopStick();
		return FReply::Unhandled();
	}
	if (!StickTimer.IsValid())
	{
		StickTimer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismScrollFrame::HandleStickTimer));
	}
	return FReply::Handled();
}

void SPrismScrollFrame::OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusChanging(PreviousFocusPath, NewWidgetPath, InFocusEvent);
	// Focus moving out takes the stick's events with it, so the last tilt would never be cleared.
	if (!NewWidgetPath.ContainsWidget(this))
	{
		StopStick();
	}
}

void SPrismScrollFrame::AdvanceStick(float DeltaTime)
{
	if (StickTilt == 0.f)
	{
		return;
	}
	// Up on the stick is positive and scrolls back towards the start; right scrolls forward.
	const float Direction = Orientation == Orient_Vertical ? -StickTilt : StickTilt;
	OnScrollBy.ExecuteIfBound(Direction * StickSpeed * DeltaTime);
}

void SPrismScrollFrame::StopStick()
{
	StickTilt = 0.f;
	if (const TSharedPtr<FActiveTimerHandle> Pinned = StickTimer.Pin())
	{
		UnRegisterActiveTimer(Pinned.ToSharedRef());
	}
	StickTimer.Reset();
}

EActiveTimerReturnType SPrismScrollFrame::HandleStickTimer(double CurrentTime, float DeltaTime)
{
	AdvanceStick(DeltaTime);
	if (StickTilt != 0.f && bRightStick)
	{
		return EActiveTimerReturnType::Continue;
	}
	StickTimer.Reset();
	return EActiveTimerReturnType::Stop;
}

void SPrismScrollFrame::SetPlacement(EPrismScrollBarPlacement InPlacement, float InGap, EOrientation InOrientation)
{
	InGap = FMath::Max(InGap, 0.f);
	if (Placement == InPlacement && Gap == InGap && Orientation == InOrientation)
	{
		return;
	}
	Placement = InPlacement;
	Gap = InGap;
	Orientation = InOrientation;
	RebuildLayout();
}

void SPrismScrollFrame::RebuildLayout()
{
	const TSharedRef<SWidget> Scrolled = Content.ToSharedRef();
	const TSharedRef<SPrismScrollBar> Bar = ScrollBar.ToSharedRef();
	const TSharedRef<SPrismScrollEdges> Strips = Edges.ToSharedRef();
	const bool bVertical = Orientation == Orient_Vertical;

	if (Placement == EPrismScrollBarPlacement::Overlay)
	{
		// The bar sits on the content's far edge (right, or bottom); Gap keeps it off that edge. The strips go between.
		ChildSlot
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				BehindContent.ToSharedRef()
			]
			+ SOverlay::Slot()
			[
				Scrolled
			]
			+ SOverlay::Slot()
			[
				Strips
			]
			+ SOverlay::Slot()
			.HAlign(bVertical ? HAlign_Right : HAlign_Fill)
			.VAlign(bVertical ? VAlign_Fill : VAlign_Bottom)
			.Padding(bVertical ? FMargin(0.f, 0.f, Gap, 0.f) : FMargin(0.f, 0.f, 0.f, Gap))
			[
				Bar
			]
		];
		return;
	}

	const TSharedRef<SWidget> ContentWithStrips = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			BehindContent.ToSharedRef()
		]
		+ SOverlay::Slot()
		[
			Scrolled
		]
		+ SOverlay::Slot()
		[
			Strips
		];

	if (bVertical)
	{
		ChildSlot
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				ContentWithStrips
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(Gap, 0.f, 0.f, 0.f))
			[
				Bar
			]
		];
	}
	else
	{
		ChildSlot
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			[
				ContentWithStrips
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, Gap, 0.f, 0.f))
			[
				Bar
			]
		];
	}
}
