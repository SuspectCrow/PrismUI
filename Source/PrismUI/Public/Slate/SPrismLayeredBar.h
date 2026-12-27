#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapePainter.h"
#include "Slate/PrismBarGeometry.h"
#include "Slate/PrismLayeredBarRanges.h"
#include "Styling/SlateBrush.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class FActiveTimerHandle;

/** One layer of SPrismLayeredBar, resolved to plain values. */
struct FPrismBarLayerSetup
{
	FPrismBarLayerRule Rule;

	/** The layer's shape: at the full length of a segment, or the size of its range with bOwnShape. */
	FPrismShapeDesc Shape;

	/** True: the layer is a shape of its own the size of its range. False: it is cut out of a full-length shape. */
	bool bOwnShape = false;

	/** Trail layers: seconds to wait after the target shrank, and catch-up speed in bar lengths per second. */
	float TrailDelay = 0.5f;
	float TrailSpeed = 0.5f;

	/** Drawn centred on the range while it is not empty, when bHasIcon. Its size is the brush's Image Size. */
	bool bHasIcon = false;
	FSlateBrush Icon;
	FLinearColor IconColor = FLinearColor::White;
	EPrismBarIconPlacement IconPlacement = EPrismBarIconPlacement::Above;

	/** The layer's opacity goes from 1 down to PulseMinOpacity and back every PulsePeriod seconds while it is visible. */
	bool bPulse = false;
	float PulseMinOpacity = 0.4f;
	float PulsePeriod = 1.f;
};

/** A marker line across SPrismLayeredBar, resolved to plain values. */
struct FPrismBarMarkerSetup
{
	FPrismShapeDesc Shape;

	/** Thickness along the bar, and how far the line reaches past each edge of the bar (negative: short of it). */
	float Width = 2.f;
	float Overhang = 0.f;

	bool operator==(const FPrismBarMarkerSetup& Other) const { return Shape == Other.Shape && Width == Other.Width && Overhang == Other.Overhang; }
};

/**
 * A bar that draws one track and several layers inside it, each over a range worked out from values
 * (PrismLayeredBarRanges). Values are shares of the bar (0..1); the widget that owns it converts game units.
 *
 * A layer is drawn at the full length of its segment and clipped to its range, so the shape's rounded ends stay
 * round however the ranges meet, and a moving range never rebuilds a mesh. A layer with its own shape is drawn at
 * the size of its range instead, with a gap to its neighbours; its mesh is rebuilt while the range moves. The widget
 * ticks only while a value or a trail moves.
 */
class PRISMUI_API SPrismLayeredBar : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismLayeredBar)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetTrackShape(const FPrismShapeDesc& InShape);
	void SetLayout(const FPrismProgressLayout& InLayout);

	/** Space between a layer with its own shape and its neighbours. */
	void SetLayerGap(float InGap);

	/** Space between the bar and the icons above or below it. */
	void SetIconSpacing(float InSpacing);

	/**
	 * Where along the bar a layer's icon is centred, in the bar's local space: the middle of the range's pieces,
	 * moved inward so an icon IconLength long stays on the bar. False when the range has nothing to draw.
	 */
	static bool ComputeIconCenter(const FPrismProgressLayout& Layout, FVector2f BarSize, const FPrismBarRange& Range, float IconLength, float& OutCenter);

	/** A layer's opacity from its pulse now: 1 without a pulse. */
	float GetPulseOpacity(int32 Index) const;

	/** A tick every IntervalShare of the bar (0: none), drawn with the given look. */
	void SetTicks(float IntervalShare, const FPrismBarMarkerSetup& InLook);

	/** Replaces the named markers. A marker that keeps its index keeps its value; a new one is hidden until set. */
	void SetMarkers(TConstArrayView<FPrismBarMarkerSetup> InMarkers);

	/** Places a marker at a share of the bar. 0 or less, or past the end, hides it. */
	void SetMarkerValue(int32 Index, float InShare);
	float GetMarkerValue(int32 Index) const;

	/** Most ticks a bar draws, so a tiny interval cannot flood the frame. */
	static constexpr int32 MaxTicks = 256;

	/** Where the ticks go, as shares of the bar: every IntervalShare, not at 0 or 1. */
	static void ComputeTickShares(float IntervalShare, TArray<float, TInlineAllocator<32>>& OutShares);

	/** Where along the bar a share of it lies, in the bar's local space, segments and padding included. */
	static bool ComputeMarkerPosition(const FPrismProgressLayout& Layout, FVector2f BarSize, float Share, float& OutPosition);

	/**
	 * The pieces a layer with its own shape is drawn as: its range's pieces, each shortened by half the gap at an end
	 * that is not an end of its segment. A piece that the gap uses up is dropped.
	 */
	static void ComputeOwnShapePieces(const FPrismProgressLayout& Layout, FVector2f BarSize, const FPrismBarRange& Range, float LayerGap, TArray<FPrismProgressPiece, TInlineAllocator<16>>& OutPieces);

	/** Replaces the layers. A layer that keeps its index keeps its value; a new one starts at 0. */
	void SetLayers(TConstArrayView<FPrismBarLayerSetup> InLayers);
	int32 GetNumLayers() const { return Layers.Num(); }

	/**
	 * Sets a layer's value as a share of the bar (0..1). With a transition it moves there over time. A Trail layer
	 * takes no value: it follows its target.
	 */
	void SetLayerValue(int32 Index, float InValue, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());

	/** The value a layer shows now (mid-way while animating; a trail's current end). */
	float GetDisplayedValue(int32 Index) const;
	float GetTargetValue(int32 Index) const;

	/** Puts every trail on its target's end, with nothing to catch up: for a bar being set up rather than hit. */
	void SnapTrails();

	/** Each layer's range as drawn now. */
	TConstArrayView<FPrismBarRange> GetRanges() const { return Ranges; }

	bool IsAnimating() const;

	/** Moves values and trails forward. The active timer calls this; tests may call it directly. */
	void AdvanceTime(float DeltaTime);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	struct FLayerState
	{
		float TrailDelay = 0.f;
		float TrailSpeed = 0.f;

		float Displayed = 0.f;
		float Target = 0.f;
		float Start = 0.f;
		FPrismResolvedTransition Transition;
		float Elapsed = 0.f;
		bool bAnimating = false;

		/** Trail layers: the target's end at the last update, and seconds still to wait before catching up. */
		float LastTargetEnd = 0.f;
		float TrailWait = 0.f;

		bool bOwnShape = false;

		bool bHasIcon = false;
		FSlateBrush Icon;
		FLinearColor IconColor = FLinearColor::White;
		EPrismBarIconPlacement IconPlacement = EPrismBarIconPlacement::Above;

		bool bPulse = false;
		float PulseMinOpacity = 1.f;
		float PulsePeriod = 1.f;

		/** Whole segments use Painter. With its own shape, the first and last cut pieces have their own, so each keeps its mesh. */
		FPrismShapePainter Painter;
		FPrismShapePainter CutPainters[2];
	};

	/** Works out the ranges from the displayed values and moves the trails by DeltaTime. */
	void UpdateRangesAndTrails(float DeltaTime);
	void ComputeRanges();
	float GetTrailTargetEnd(int32 TrailIndex) const;

	void UpdateTimer();
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);

	FPrismShapePainter TrackPainter;
	FPrismProgressLayout Layout;
	float LayerGap = 0.f;
	float IconSpacing = 0.f;

	struct FMarkerState
	{
		FPrismBarMarkerSetup Setup;
		float Share = 0.f;
		FPrismShapePainter Painter;
	};

	/** Every tick has the same size, so one painter keeps one cached mesh for all of them. */
	float TickInterval = 0.f;
	FPrismBarMarkerSetup TickSetup;
	FPrismShapePainter TickPainter;
	TArray<FMarkerState, TInlineAllocator<4>> Markers;

	/** Draws one marker line at a share of the bar. Returns the highest layer used. */
	int32 PaintMarker(const FPrismShapePainter& Painter, const FPrismBarMarkerSetup& Setup, float Share, const FGeometry& AllottedGeometry, FVector2f BarSize, FVector2f BarOffset, FSlateWindowElementList& OutDrawElements, int32 Layer, const FLinearColor& Tint) const;

	/** Seconds the pulses have run. Advances only while a pulsing layer is visible. */
	float PulseTime = 0.f;

	/** Room across the bar taken by the icons before (above, or left of a vertical bar) and after it. 0 without icons. */
	float GetIconBand(EPrismBarIconPlacement Placement) const;
	bool IsPulseVisible() const;

	/** Kept apart from the states so they can be passed to PrismLayeredBarRanges as they are. */
	TArray<FPrismBarLayerRule, TInlineAllocator<8>> Rules;
	TArray<FLayerState, TInlineAllocator<8>> Layers;
	TArray<FPrismBarRange, TInlineAllocator<8>> Ranges;

	TWeakPtr<FActiveTimerHandle> Timer;
};
