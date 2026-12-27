#pragma once

#include "CoreMinimal.h"
#include "Core/PrismBusyGate.h"
#include "Core/PrismEnums.h"
#include "Rendering/PrismPath.h"
#include "Rendering/PrismShapePainter.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class FActiveTimerHandle;

/** A spinner's design with every token resolved: what SPrismSpinner draws. */
struct PRISMUI_API FPrismSpinnerParams
{
	EPrismSpinnerKind Kind = EPrismSpinnerKind::Ring;
	float Size = 24.f;
	float Height = 24.f;
	float BarLength = 120.f;
	EPrismBarShape BarShape = EPrismBarShape::Straight;
	float WaveHeight = 4.f;
	float WaveCount = 2.f;
	float Bend = 12.f;
	FLinearColor Color = FLinearColor::White;
	FLinearColor TrackColor = FLinearColor::Transparent;
	bool bUseContentColor = false;
	float Thickness = 3.f;
	EPrismOutlineShape OutlineShape = EPrismOutlineShape::Rectangle;
	float CornerRadius = 4.f;
	int32 Sides = 5;
	float Rotation = 0.f;
	float ArcLength = 0.28f;
	int32 ArcCount = 1;
	float ArcGap = 0.1f;
	EPrismArcMotion ArcMotion = EPrismArcMotion::Fixed;
	float MinArcLength = 0.05f;
	float GrowCycleTime = 1.4f;
	bool bRoundCaps = false;
	float RevolutionTime = 0.8f;
	int32 DotCount = 3;
	float DotSize = 8.f;
	float DotGap = 6.f;
	EPrismDotsMotion DotMotion = EPrismDotsMotion::Bounce;
	float CycleTime = 1.05f;

	/** Seconds for one lap (Ring, Outline), one crossing (Bar) or one round of the dots. */
	float GetPeriod() const;

	/** Seconds for the moving piece to grow and shrink back once. */
	float GetGrowPeriod() const;

	/** Whether the spinner draws a piece moving along a path: Ring, Outline or Bar. */
	bool IsPathKind() const { return Kind != EPrismSpinnerKind::Dots; }

	bool operator==(const FPrismSpinnerParams& Other) const;
};

/** Where one dot is in its round: how high it jumps (in dot sizes), how big it is and how strongly it shows. */
struct PRISMUI_API FPrismDotPose
{
	float Lift = 0.f;
	float Scale = 1.f;
	float Opacity = 1.f;

	/** The pose of dot Index (0 is the first) of Count when the round is at Phase (0..1). */
	static FPrismDotPose Compute(EPrismDotsMotion Motion, float Phase, int32 Index, int32 Count = 3);
};

/** The part of a path the moving piece covers, as shares of the path's length (1 is the whole path). */
struct PRISMUI_API FPrismArcSpan
{
	/** Where the piece's tail is. Ring and Outline: 0..1 around the path. Bar: may lie before 0 or past 1, off the bar. */
	float Start = 0.f;
	float Length = 0.f;

	/**
	 * The span of piece Piece (0 is the first of Arc Count) at a moment: Phase is how far through a lap or crossing (0..1); GrowCycles counts grow-and-shrink rounds
	 * since the start (only its growth matters with Fixed). Growing, the tail stays and the head runs ahead; shrinking,
	 * the head stays and the tail catches up, so each round moves the piece on by the difference of its lengths.
	 */
	static FPrismArcSpan Compute(const FPrismSpinnerParams& Params, float Phase, double GrowCycles, int32 Piece = 0);
};

/**
 * A busy indicator that moves while active: a piece running along a ring, an outline or a bar, or three dots lighting up
 * in turn.
 *
 * Set Active starts and ends the work; a busy gate decides when the spinner appears (after the show delay) and goes
 * (after the minimum show time). It runs an active timer only while waiting or showing, and Slate runs that timer only
 * while the spinner is painted, so a stopped or hidden spinner costs nothing.
 */
class PRISMUI_API SPrismSpinner : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismSpinner)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetParams(const FPrismSpinnerParams& InParams);
	const FPrismSpinnerParams& GetParams() const { return Params; }

	/** Seconds before an active spinner appears, and the least time it stays once it has. */
	void SetTiming(float InShowDelay, float InMinShowTime);

	/** True: a stopped spinner keeps its size and draws nothing. False: it takes no room while stopped. */
	void SetKeepSpaceWhenStopped(bool bInKeepSpace);

	/** Starts (true) or ends (false) the work the spinner stands for. */
	void SetActive(bool bInActive);

	/** Shows or hides at once, skipping the delay and the minimum time: rebuilding, editing, the designer. */
	void SetActiveImmediate(bool bInActive);

	bool IsActive() const { return Gate.IsBusy(); }

	/** Whether the spinner is drawn now: active past the delay, or ending but still within the minimum time. */
	bool IsShown() const { return Gate.IsShown(); }

	/** Whether the spinner needs its timer: waiting for the delay, turning, or within the minimum time. */
	bool IsAnimating() const { return Gate.IsShown() || Gate.NeedsUpdates(); }

	/** How far through a lap or crossing (path kinds) or a round (dots) it is, 0..1. */
	float GetPhase() const { return Phase; }

	/** Grow-and-shrink rounds of the moving piece since it first showed. */
	double GetGrowCycles() const { return GrowCycles; }

	/** Moves time forward. The active timer calls this; tests may call it directly. */
	void AdvanceTime(float DeltaTime);

	/** The path the moving piece runs along in a room of this size, centred, in local units. */
	void BuildPath(FVector2f RoomSize, PrismPath::FPath& OutPath) const;

	/** The width of the path's line (Bar: the bar's height) in a room of this size. */
	float GetLineWidth(FVector2f RoomSize) const;

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** The most dots a spinner shows: Dot Count is held to 2..MaxDotCount. */
	static constexpr int32 MinDotCount = 2;
	static constexpr int32 MaxDotCount = 7;
	static constexpr int32 MaxArcCount = 6;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	void UpdateTimer();
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);

	/** A change of shown: a spinner that gives up its room when stopped needs a new layout, the others a repaint. */
	void HandleShownChanged();

	int32 PaintPath(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FLinearColor& Color, const FLinearColor& TrackColor) const;
	int32 PaintDots(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FLinearColor& Color) const;
	/** Draws the track (when given) and the pieces over it as one element: one draw call. */
	void PaintMeshes(const PrismPath::FStrokeMesh* Track, const FLinearColor& TrackColor, const PrismPath::FStrokeMesh& Piece, const FLinearColor& Color, const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const;

	FPrismSpinnerParams Params;

	/**
	 * The mesh of each dot: a white round shape, tinted when painted. Dots grow through the geometry's scale, so a mesh
	 * is rebuilt only when its dot's scale has moved more than the painter's tolerance; one painter each keeps them
	 * from fighting over it. The spinner writes every dot's mesh into one element itself.
	 */
	FPrismShapePainter DotPainters[MaxDotCount];

	/**
	 * The path and the track's line along it, kept until the params, the room or the pixel size change; the moving
	 * piece is cut from the path each frame into reused arrays. Set while painting, hence mutable.
	 */
	mutable PrismPath::FPath Path;
	mutable PrismPath::FStrokeMesh TrackMesh;
	mutable PrismPath::FStrokeMesh PieceMesh;
	mutable TArray<FVector2f> PiecePoints;
	mutable TArray<FSlateVertex> ScratchVertices;
	mutable TArray<SlateIndex> ScratchIndices;
	mutable FVector2f PathRoomSize = FVector2f(-1.f, -1.f);
	mutable float TrackEdgeWidth = 0.f;
	mutable bool bPathDirty = true;

	FPrismBusyGate Gate;
	bool bKeepSpaceWhenStopped = true;

	/** The spinner's own clock: it moves only while the timer runs, which is all the gate needs. */
	double Clock = 0.0;
	float Phase = 0.f;
	double GrowCycles = 0.0;

	TWeakPtr<FActiveTimerHandle> Timer;
};
