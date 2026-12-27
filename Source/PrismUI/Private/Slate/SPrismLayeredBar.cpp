#include "Slate/SPrismLayeredBar.h"

#include "Layout/Clipping.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"

namespace PrismLayeredBarPrivate
{
	/** A target end that drops by less than this share of the bar is not a hit: it does not restart a trail's wait. */
	constexpr float MinShrink = 1.e-5f;
}

void SPrismLayeredBar::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
}

void SPrismLayeredBar::SetTrackShape(const FPrismShapeDesc& InShape)
{
	if (TrackPainter.SetShape(InShape))
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLayeredBar::SetLayout(const FPrismProgressLayout& InLayout)
{
	if (!(Layout == InLayout))
	{
		Layout = InLayout;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void SPrismLayeredBar::SetLayerGap(float InGap)
{
	InGap = FMath::Max(InGap, 0.f);
	if (LayerGap != InGap)
	{
		LayerGap = InGap;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLayeredBar::ComputeOwnShapePieces(const FPrismProgressLayout& Layout, FVector2f BarSize, const FPrismBarRange& Range, float InLayerGap, TArray<FPrismProgressPiece, TInlineAllocator<16>>& OutPieces)
{
	PrismBarGeometry::ComputePieces(Layout, BarSize, Range.From, Range.To, Layout.FillPadding, OutPieces);

	const int32 Axis = Layout.IsVertical() ? 1 : 0;
	const float HalfGap = FMath::Max(InLayerGap, 0.f) * 0.5f;
	for (int32 Index = OutPieces.Num() - 1; Index >= 0; --Index)
	{
		FPrismProgressPiece& Piece = OutPieces[Index];
		const float SegmentLow = Piece.SegmentPosition[Axis];
		const float SegmentHigh = SegmentLow + Piece.SegmentSize[Axis];
		float Low = Piece.Position[Axis];
		float High = Low + Piece.Size[Axis];

		// The ends of a segment are the ends of the track's shape: no neighbour there to keep a gap from.
		constexpr float Tolerance = 0.01f;
		if (Low > SegmentLow + Tolerance)
		{
			Low += HalfGap;
		}
		if (High < SegmentHigh - Tolerance)
		{
			High -= HalfGap;
		}
		if (High - Low <= 0.f)
		{
			OutPieces.RemoveAt(Index, EAllowShrinking::No);
			continue;
		}
		Piece.Position[Axis] = Low;
		Piece.Size[Axis] = High - Low;
		// The shape is drawn at the piece itself.
		Piece.SegmentPosition = Piece.Position;
		Piece.SegmentSize = Piece.Size;
	}
}

void SPrismLayeredBar::SetLayers(TConstArrayView<FPrismBarLayerSetup> InLayers)
{
	const int32 OldNum = Layers.Num();
	bool bChanged = OldNum != InLayers.Num();
	// Icons above or below the bar change the size it asks for.
	bool bLayoutChanged = bChanged;
	TArray<bool, TInlineAllocator<8>> RuleChanged;
	RuleChanged.Init(false, InLayers.Num());
	Rules.SetNum(InLayers.Num());
	Layers.SetNum(InLayers.Num());

	for (int32 Index = 0; Index < InLayers.Num(); ++Index)
	{
		const FPrismBarLayerSetup& Setup = InLayers[Index];
		FLayerState& State = Layers[Index];
		RuleChanged[Index] = Index >= OldNum || !(Rules[Index] == Setup.Rule);
		bChanged |= RuleChanged[Index];
		bChanged |= State.Painter.SetShape(Setup.Shape);
		State.CutPainters[0].SetShape(Setup.Shape);
		State.CutPainters[1].SetShape(Setup.Shape);
		bChanged |= State.bOwnShape != Setup.bOwnShape;
		State.bOwnShape = Setup.bOwnShape;

		const bool bIconSizeChanged = State.bHasIcon != Setup.bHasIcon || State.IconPlacement != Setup.IconPlacement || FVector2f(State.Icon.ImageSize) != FVector2f(Setup.Icon.ImageSize);
		bChanged |= bIconSizeChanged || !(State.Icon == Setup.Icon) || State.IconColor != Setup.IconColor;
		bLayoutChanged |= bIconSizeChanged;
		State.bHasIcon = Setup.bHasIcon;
		State.Icon = Setup.Icon;
		State.IconColor = Setup.IconColor;
		State.IconPlacement = Setup.IconPlacement;

		bChanged |= State.bPulse != Setup.bPulse || State.PulseMinOpacity != Setup.PulseMinOpacity || State.PulsePeriod != Setup.PulsePeriod;
		State.bPulse = Setup.bPulse;
		State.PulseMinOpacity = FMath::Clamp(Setup.PulseMinOpacity, 0.f, 1.f);
		State.PulsePeriod = FMath::Max(Setup.PulsePeriod, 0.05f);
		Rules[Index] = Setup.Rule;
		State.TrailDelay = FMath::Max(Setup.TrailDelay, 0.f);
		State.TrailSpeed = FMath::Max(Setup.TrailSpeed, UE_KINDA_SMALL_NUMBER);
	}

	if (bChanged)
	{
		ComputeRanges();
		// A trail that is new or now follows something else starts where its target ends: it has seen no hit yet.
		for (int32 Index = 0; Index < Layers.Num(); ++Index)
		{
			if (RuleChanged[Index] && Rules[Index].Kind == EPrismBarLayerKind::Trail)
			{
				FLayerState& State = Layers[Index];
				State.Displayed = State.Target = State.LastTargetEnd = GetTrailTargetEnd(Index);
				State.TrailWait = 0.f;
			}
		}
		UpdateRangesAndTrails(0.f);
		Invalidate(bLayoutChanged ? EInvalidateWidgetReason::Layout : EInvalidateWidgetReason::Paint);
		UpdateTimer();
	}
}

void SPrismLayeredBar::SetIconSpacing(float InSpacing)
{
	InSpacing = FMath::Max(InSpacing, 0.f);
	if (IconSpacing != InSpacing)
	{
		IconSpacing = InSpacing;
		Invalidate(EInvalidateWidgetReason::Layout);
	}
}

bool SPrismLayeredBar::ComputeIconCenter(const FPrismProgressLayout& Layout, FVector2f BarSize, const FPrismBarRange& Range, float IconLength, float& OutCenter)
{
	TArray<FPrismProgressPiece, TInlineAllocator<16>> Pieces;
	PrismBarGeometry::ComputePieces(Layout, BarSize, Range.From, Range.To, Layout.FillPadding, Pieces);
	if (Pieces.Num() == 0)
	{
		return false;
	}
	const int32 Axis = Layout.IsVertical() ? 1 : 0;
	float Low = TNumericLimits<float>::Max();
	float High = TNumericLimits<float>::Lowest();
	for (const FPrismProgressPiece& Piece : Pieces)
	{
		Low = FMath::Min(Low, Piece.Position[Axis]);
		High = FMath::Max(High, Piece.Position[Axis] + Piece.Size[Axis]);
	}
	const float BarLength = BarSize[Axis];
	const float Half = FMath::Min(IconLength * 0.5f, BarLength * 0.5f);
	OutCenter = FMath::Clamp((Low + High) * 0.5f, Half, BarLength - Half);
	return true;
}

float SPrismLayeredBar::GetPulseOpacity(int32 Index) const
{
	if (!Layers.IsValidIndex(Index) || !Layers[Index].bPulse)
	{
		return 1.f;
	}
	const FLayerState& State = Layers[Index];
	const float Wave = 0.5f + 0.5f * FMath::Cos(UE_TWO_PI * PulseTime / State.PulsePeriod);
	return FMath::Lerp(State.PulseMinOpacity, 1.f, Wave);
}

void SPrismLayeredBar::SetTicks(float IntervalShare, const FPrismBarMarkerSetup& InLook)
{
	IntervalShare = FMath::Max(IntervalShare, 0.f);
	const bool bShapeChanged = TickPainter.SetShape(InLook.Shape);
	if (bShapeChanged || TickInterval != IntervalShare || !(TickSetup == InLook))
	{
		TickInterval = IntervalShare;
		TickSetup = InLook;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLayeredBar::SetMarkers(TConstArrayView<FPrismBarMarkerSetup> InMarkers)
{
	bool bChanged = Markers.Num() != InMarkers.Num();
	Markers.SetNum(InMarkers.Num());
	for (int32 Index = 0; Index < InMarkers.Num(); ++Index)
	{
		FMarkerState& State = Markers[Index];
		bChanged |= State.Painter.SetShape(InMarkers[Index].Shape);
		bChanged |= !(State.Setup == InMarkers[Index]);
		State.Setup = InMarkers[Index];
	}
	if (bChanged)
	{
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SPrismLayeredBar::SetMarkerValue(int32 Index, float InShare)
{
	if (Markers.IsValidIndex(Index) && Markers[Index].Share != InShare)
	{
		Markers[Index].Share = InShare;
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

float SPrismLayeredBar::GetMarkerValue(int32 Index) const
{
	return Markers.IsValidIndex(Index) ? Markers[Index].Share : 0.f;
}

void SPrismLayeredBar::ComputeTickShares(float IntervalShare, TArray<float, TInlineAllocator<32>>& OutShares)
{
	OutShares.Reset();
	if (IntervalShare <= 0.f)
	{
		return;
	}
	// A tick this close to the end would sit on the bar's rounded end, where it reads as part of the outline.
	constexpr float EndTolerance = 1.e-4f;
	for (int32 Step = 1; OutShares.Num() < MaxTicks; ++Step)
	{
		const float Share = IntervalShare * static_cast<float>(Step);
		if (Share >= 1.f - EndTolerance)
		{
			break;
		}
		OutShares.Add(Share);
	}
}

bool SPrismLayeredBar::ComputeMarkerPosition(const FPrismProgressLayout& Layout, FVector2f BarSize, float Share, float& OutPosition)
{
	if (Share <= 0.f || Share > 1.f)
	{
		return false;
	}
	TArray<FPrismProgressPiece, TInlineAllocator<16>> Pieces;
	PrismBarGeometry::ComputePieces(Layout, BarSize, 0.f, Share, Layout.FillPadding, Pieces);
	if (Pieces.Num() == 0)
	{
		return false;
	}
	// Pieces come in order from the start side; the last one ends at the share. A reversed bar grows towards 0.
	const bool bReversed = Layout.Direction == EPrismProgressDirection::RightToLeft || Layout.Direction == EPrismProgressDirection::BottomToTop;
	const int32 Axis = Layout.IsVertical() ? 1 : 0;
	const FPrismProgressPiece& Last = Pieces.Last();
	OutPosition = bReversed ? Last.Position[Axis] : Last.Position[Axis] + Last.Size[Axis];
	return true;
}

int32 SPrismLayeredBar::PaintMarker(const FPrismShapePainter& Painter, const FPrismBarMarkerSetup& Setup, float Share, const FGeometry& AllottedGeometry, FVector2f BarSize, FVector2f BarOffset, FSlateWindowElementList& OutDrawElements, int32 Layer, const FLinearColor& Tint) const
{
	float Position = 0.f;
	if (Setup.Width <= 0.f || !ComputeMarkerPosition(Layout, BarSize, Share, Position))
	{
		return Layer;
	}
	const bool bVertical = Layout.IsVertical();
	const float Cross = (bVertical ? BarSize.X : BarSize.Y) + 2.f * Setup.Overhang;
	if (Cross <= 0.f)
	{
		return Layer;
	}
	const float MainStart = Position - Setup.Width * 0.5f;
	const FVector2f Size = bVertical ? FVector2f(Cross, Setup.Width) : FVector2f(Setup.Width, Cross);
	const FVector2f Offset = bVertical ? FVector2f(-Setup.Overhang, MainStart) : FVector2f(MainStart, -Setup.Overhang);
	const FGeometry MarkerGeometry = AllottedGeometry.MakeChild(Size, FSlateLayoutTransform(BarOffset + Offset));
	return Painter.Paint(OutDrawElements, Layer, MarkerGeometry, Tint, ESlateDrawEffect::None);
}

bool SPrismLayeredBar::IsPulseVisible() const
{
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		if (Layers[Index].bPulse && Ranges.IsValidIndex(Index) && !Ranges[Index].IsEmpty())
		{
			return true;
		}
	}
	return false;
}

float SPrismLayeredBar::GetIconBand(EPrismBarIconPlacement Placement) const
{
	const bool bVertical = Layout.IsVertical();
	float Band = 0.f;
	for (const FLayerState& State : Layers)
	{
		if (State.bHasIcon && State.IconPlacement == Placement)
		{
			Band = FMath::Max(Band, static_cast<float>(bVertical ? State.Icon.ImageSize.X : State.Icon.ImageSize.Y));
		}
	}
	return Band > 0.f ? Band + IconSpacing : 0.f;
}

void SPrismLayeredBar::SetLayerValue(int32 Index, float InValue, const FPrismResolvedTransition& InTransition)
{
	if (!Layers.IsValidIndex(Index) || Rules[Index].Kind == EPrismBarLayerKind::Trail)
	{
		return;
	}
	FLayerState& State = Layers[Index];
	InValue = FMath::Clamp(InValue, 0.f, 1.f);
	if (InValue == State.Target && (State.bAnimating || State.Displayed == State.Target))
	{
		return;
	}

	State.Target = InValue;
	if (InTransition.IsInstant())
	{
		State.Displayed = State.Target;
		State.bAnimating = false;
	}
	else
	{
		// Start from what is shown now, so a value that changes mid-animation does not jump.
		State.Start = State.Displayed;
		State.Transition = InTransition;
		State.Elapsed = 0.f;
		State.bAnimating = true;
	}
	UpdateRangesAndTrails(0.f);
	Invalidate(EInvalidateWidgetReason::Paint);
	UpdateTimer();
}

float SPrismLayeredBar::GetDisplayedValue(int32 Index) const
{
	return Layers.IsValidIndex(Index) ? Layers[Index].Displayed : 0.f;
}

float SPrismLayeredBar::GetTargetValue(int32 Index) const
{
	return Layers.IsValidIndex(Index) ? Layers[Index].Target : 0.f;
}

void SPrismLayeredBar::SnapTrails()
{
	ComputeRanges();
	bool bChanged = false;
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		if (Rules[Index].Kind == EPrismBarLayerKind::Trail)
		{
			FLayerState& State = Layers[Index];
			const float End = GetTrailTargetEnd(Index);
			bChanged |= State.Displayed != End;
			State.Displayed = State.Target = State.LastTargetEnd = End;
			State.TrailWait = 0.f;
		}
	}
	if (bChanged)
	{
		ComputeRanges();
		Invalidate(EInvalidateWidgetReason::Paint);
	}
}

bool SPrismLayeredBar::IsAnimating() const
{
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		const FLayerState& State = Layers[Index];
		if (State.bAnimating)
		{
			return true;
		}
		if (Rules[Index].Kind == EPrismBarLayerKind::Trail && State.Displayed > GetTrailTargetEnd(Index))
		{
			return true;
		}
	}
	return IsPulseVisible();
}

void SPrismLayeredBar::AdvanceTime(float DeltaTime)
{
	DeltaTime = FMath::Max(DeltaTime, 0.f);
	for (FLayerState& State : Layers)
	{
		if (State.bAnimating)
		{
			State.Elapsed += DeltaTime;
			if (State.Transition.IsFinished(State.Elapsed))
			{
				State.Displayed = State.Target;
				State.bAnimating = false;
			}
			else
			{
				State.Displayed = FMath::Clamp(FMath::Lerp(State.Start, State.Target, State.Transition.Evaluate(State.Elapsed)), 0.f, 1.f);
			}
		}
	}
	if (IsPulseVisible())
	{
		// Wrapped so the clock never loses float precision in a long session. An hour is a whole number of any
		// period a designer would pick only by chance, so a tiny jump in phase can happen once an hour.
		constexpr float PulseClockWrap = 3600.f;
		PulseTime = FMath::Fmod(PulseTime + DeltaTime, PulseClockWrap);
	}
	UpdateRangesAndTrails(DeltaTime);
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPrismLayeredBar::ComputeRanges()
{
	TArray<float, TInlineAllocator<8>> Values;
	Values.SetNumUninitialized(Layers.Num());
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		Values[Index] = Layers[Index].Displayed;
	}
	PrismLayeredBarRanges::Compute(Rules, Values, Ranges);
}

float SPrismLayeredBar::GetTrailTargetEnd(int32 TrailIndex) const
{
	const int32 Target = Rules[TrailIndex].Target;
	return Ranges.IsValidIndex(Target) ? Ranges[Target].To : 0.f;
}

void SPrismLayeredBar::UpdateRangesAndTrails(float DeltaTime)
{
	// The trails' ends do not change any other layer's range, so their targets' ends are known after one pass.
	ComputeRanges();

	bool bTrailMoved = false;
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		if (Rules[Index].Kind != EPrismBarLayerKind::Trail)
		{
			continue;
		}
		FLayerState& State = Layers[Index];
		const float End = GetTrailTargetEnd(Index);
		const float Before = State.Displayed;

		if (End >= State.Displayed)
		{
			// The target grew past the trail (healing): nothing to show, the trail is simply there.
			State.Displayed = End;
			State.TrailWait = 0.f;
		}
		else if (End < State.LastTargetEnd - PrismLayeredBarPrivate::MinShrink)
		{
			// A new hit, or the target still shrinking: wait again before catching up.
			State.TrailWait = State.TrailDelay;
		}
		else
		{
			float MoveTime = DeltaTime;
			if (State.TrailWait > 0.f)
			{
				// Time left over after the wait ends in this step is spent moving.
				MoveTime = FMath::Max(DeltaTime - State.TrailWait, 0.f);
				State.TrailWait = FMath::Max(State.TrailWait - DeltaTime, 0.f);
			}
			State.Displayed = FMath::Max(End, State.Displayed - State.TrailSpeed * MoveTime);
		}
		State.Target = End;
		State.LastTargetEnd = End;
		bTrailMoved |= State.Displayed != Before;
	}

	if (bTrailMoved)
	{
		ComputeRanges();
	}
}

void SPrismLayeredBar::UpdateTimer()
{
	if (IsAnimating() && !Timer.IsValid())
	{
		Timer = RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SPrismLayeredBar::HandleTimer));
	}
}

EActiveTimerReturnType SPrismLayeredBar::HandleTimer(double CurrentTime, float DeltaTime)
{
	AdvanceTime(DeltaTime);
	if (IsAnimating())
	{
		return EActiveTimerReturnType::Continue;
	}
	Timer.Reset();
	return EActiveTimerReturnType::Stop;
}

int32 SPrismLayeredBar::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const bool bVertical = Layout.IsVertical();

	// The bar keeps its thickness. With the icon bands before and after it, it sits in the middle of whatever room
	// it was given across its axis, so icons stay next to the bar.
	const float AvailableCross = bVertical ? LocalSize.X : LocalSize.Y;
	const float BandBefore = GetIconBand(EPrismBarIconPlacement::Above);
	const float BandAfter = GetIconBand(EPrismBarIconPlacement::Below);
	const float RoomForBar = FMath::Max(AvailableCross - BandBefore - BandAfter, 0.f);
	const float Thickness = Layout.Thickness > 0.f ? FMath::Min(Layout.Thickness, RoomForBar) : RoomForBar;
	const float CrossOffset = (AvailableCross - (BandBefore + Thickness + BandAfter)) * 0.5f + BandBefore;
	const FVector2f BarSize = bVertical ? FVector2f(Thickness, LocalSize.Y) : FVector2f(LocalSize.X, Thickness);
	const FVector2f BarOffset = bVertical ? FVector2f(CrossOffset, 0.f) : FVector2f(0.f, CrossOffset);
	if (BarSize.X <= 0.f || BarSize.Y <= 0.f)
	{
		return LayerId;
	}

	const FLinearColor Tint = InWidgetStyle.GetColorAndOpacityTint();
	TArray<FPrismProgressPiece, TInlineAllocator<16>> Pieces;

	int32 MaxLayer = LayerId;
	PrismBarGeometry::ComputePieces(Layout, BarSize, 0.f, 1.f, FMargin(0.f), Pieces);
	for (const FPrismProgressPiece& Piece : Pieces)
	{
		const FGeometry PieceGeometry = AllottedGeometry.MakeChild(Piece.Size, FSlateLayoutTransform(BarOffset + Piece.Position));
		MaxLayer = FMath::Max(MaxLayer, TrackPainter.Paint(OutDrawElements, LayerId, PieceGeometry, Tint, ESlateDrawEffect::None));
	}

	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		const FPrismBarRange& Range = Ranges.IsValidIndex(Index) ? Ranges[Index] : FPrismBarRange();
		if (Range.IsEmpty())
		{
			continue;
		}
		const int32 Layer = MaxLayer + 1;
		const FLayerState& State = Layers[Index];
		FLinearColor LayerTint = Tint;
		LayerTint.A *= GetPulseOpacity(Index);

		if (State.bOwnShape)
		{
			ComputeOwnShapePieces(Layout, BarSize, Range, LayerGap, Pieces);
			int32 NumCut = 0;
			for (const FPrismProgressPiece& Piece : Pieces)
			{
				// A range cuts at most its first and last segment, so two painters keep every mesh cached at rest.
				const FPrismShapePainter& Painter = Piece.bFull ? State.Painter : State.CutPainters[FMath::Min(NumCut++, 1)];
				const FGeometry PieceGeometry = AllottedGeometry.MakeChild(Piece.Size, FSlateLayoutTransform(BarOffset + Piece.Position));
				MaxLayer = FMath::Max(MaxLayer, Painter.Paint(OutDrawElements, Layer, PieceGeometry, LayerTint, ESlateDrawEffect::None));
			}
			continue;
		}

		PrismBarGeometry::ComputePieces(Layout, BarSize, Range.From, Range.To, Layout.FillPadding, Pieces);
		for (const FPrismProgressPiece& Piece : Pieces)
		{
			// The shape always has the segment's full size; a cut piece only shows part of it.
			const FGeometry SegmentGeometry = AllottedGeometry.MakeChild(Piece.SegmentSize, FSlateLayoutTransform(BarOffset + Piece.SegmentPosition));
			if (!Piece.bFull)
			{
				OutDrawElements.PushClip(FSlateClippingZone(AllottedGeometry.MakeChild(Piece.Size, FSlateLayoutTransform(BarOffset + Piece.Position))));
			}
			MaxLayer = FMath::Max(MaxLayer, State.Painter.Paint(OutDrawElements, Layer, SegmentGeometry, LayerTint, ESlateDrawEffect::None));
			if (!Piece.bFull)
			{
				OutDrawElements.PopClip();
			}
		}
	}

	// Ticks, then named markers, above every layer.
	if (TickInterval > 0.f)
	{
		TArray<float, TInlineAllocator<32>> TickShares;
		ComputeTickShares(TickInterval, TickShares);
		const int32 TickLayer = MaxLayer + 1;
		for (const float Share : TickShares)
		{
			MaxLayer = FMath::Max(MaxLayer, PaintMarker(TickPainter, TickSetup, Share, AllottedGeometry, BarSize, BarOffset, OutDrawElements, TickLayer, Tint));
		}
	}
	for (const FMarkerState& Marker : Markers)
	{
		MaxLayer = FMath::Max(MaxLayer, PaintMarker(Marker.Painter, Marker.Setup, Marker.Share, AllottedGeometry, BarSize, BarOffset, OutDrawElements, MaxLayer + 1, Tint));
	}

	// Icons go above everything else, so a layer or a marker never hides an Inside icon.
	const int32 IconLayer = MaxLayer + 1;
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		const FLayerState& State = Layers[Index];
		float Center = 0.f;
		if (!State.bHasIcon || !Ranges.IsValidIndex(Index) || Ranges[Index].IsEmpty())
		{
			continue;
		}
		const FVector2f IconSize(State.Icon.ImageSize);
		if (!ComputeIconCenter(Layout, BarSize, Ranges[Index], bVertical ? IconSize.Y : IconSize.X, Center))
		{
			continue;
		}

		const float IconCross = bVertical ? IconSize.X : IconSize.Y;
		float CrossStart = 0.f;
		switch (State.IconPlacement)
		{
		case EPrismBarIconPlacement::Above:
			CrossStart = CrossOffset - IconSpacing - IconCross;
			break;
		case EPrismBarIconPlacement::Below:
			CrossStart = CrossOffset + Thickness + IconSpacing;
			break;
		case EPrismBarIconPlacement::Inside:
			CrossStart = CrossOffset + (Thickness - IconCross) * 0.5f;
			break;
		}
		const float MainStart = Center - (bVertical ? IconSize.Y : IconSize.X) * 0.5f;
		const FVector2f Position = bVertical ? FVector2f(CrossStart, MainStart) : FVector2f(MainStart, CrossStart);
		FSlateDrawElement::MakeBox(OutDrawElements, IconLayer, AllottedGeometry.ToPaintGeometry(IconSize, FSlateLayoutTransform(Position)), &State.Icon, ESlateDrawEffect::None, State.IconColor * Tint);
		MaxLayer = IconLayer;
	}
	return MaxLayer;
}

FVector2D SPrismLayeredBar::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	const double Thickness = FMath::Max(Layout.Thickness, 0.f) + GetIconBand(EPrismBarIconPlacement::Above) + GetIconBand(EPrismBarIconPlacement::Below);
	const double Length = FMath::Max(Layout.Length, 0.f);
	return Layout.IsVertical() ? FVector2D(Thickness, Length) : FVector2D(Length, Thickness);
}
