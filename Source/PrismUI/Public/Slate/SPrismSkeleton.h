#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Rendering/PrismPath.h"
#include "Rendering/PrismShapePainter.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class FActiveTimerHandle;
class SBox;
struct FPrismPaintStop;

/** A skeleton's design with every token resolved: what SPrismSkeleton draws. */
struct PRISMUI_API FPrismSkeletonParams
{
	FLinearColor Color = FLinearColor::Gray;
	FLinearColor HighlightColor = FLinearColor::White;
	FVector4f CornerRadii = FVector4f(0.f, 0.f, 0.f, 0.f);
	EPrismSkeletonShape Shape = EPrismSkeletonShape::Rounded;
	EPrismSkeletonMotion Motion = EPrismSkeletonMotion::Shimmer;
	float CycleTime = 1.4f;
	float ShimmerWidth = 240.f;

	bool operator==(const FPrismSkeletonParams& Other) const;
};

/** The pure rules of the skeleton's motion, apart from Slate so they can be tested. */
namespace PrismSkeleton
{
	/** Pulse: how far the block is towards its highlight colour (0..1) at a time in seconds. */
	PRISMUI_API float PulseAmount(double Time, float CycleTime);

	/**
	 * Shimmer: where the light's centre is across a window of the given width at a time in seconds. It travels from
	 * fully off the left edge to fully off the right edge in one cycle, so every block on screen sees the same light.
	 */
	PRISMUI_API float ShimmerCenter(double Time, float CycleTime, float WindowWidth, float BandWidth);

	/**
	 * The stops of the light across one block, as positions 0..1 from its left edge and strengths 0..1 in the colour's
	 * alpha: clear, full at the centre, clear. Stops past the block's edges are cut at the edges. Returns false when the
	 * light is not over the block at all.
	 */
	PRISMUI_API bool ComputeShimmerStops(float BlockLeft, float BlockWidth, float BandCenter, float BandWidth, TArray<FPrismPaintStop, TInlineAllocator<4>>& OutStops);

	/**
	 * The light over a block: the block mesh's triangles cut to the span of the stops (positions 0..1 across BlockWidth,
	 * strengths in alpha), each piece's alpha the strength at that point times the block's coverage there. The strength
	 * is linear between stops, so cutting at every stop makes it exact. Appends to Out.
	 */
	PRISMUI_API void CutToBand(TConstArrayView<FPrismMeshVertex> Vertices, TConstArrayView<SlateIndex> Indices, float BlockWidth, TConstArrayView<FPrismPaintStop> Stops, PrismPath::FStrokeMesh& Out);

	/**
	 * The skeleton's desired size. Without content it is Min Size. With content, Min Size applies only on an axis where
	 * the content has no size of its own (an empty text has no width), so a picture keeps its own shape.
	 */
	PRISMUI_API FVector2D ComputeDesiredSize(const FVector2D& ContentSize, const FVector2D& MinSize, bool bHasContent);

	/** The block's size in the room it was given: all of it, or for a Circle the largest square that fits. */
	PRISMUI_API FVector2f ComputeBlockSize(FVector2f RoomSize, EPrismSkeletonShape Shape);

	/** The block's corner radii: the look's for Rounded; for Circle, all four larger than any block, fitted to round. */
	PRISMUI_API FVector4f ComputeBlockRadii(EPrismSkeletonShape Shape, const FVector4f& CornerRadii);
}

/**
 * A grey block that stands in for content still on its way.
 *
 * With content, the block takes the content's place and size while active, and the content is hidden (it keeps its
 * layout and cannot be clicked or focused). Without content it is a block of Min Size. A Circle block is the largest
 * circle that fits, in the middle, so a wide slot never turns it into a pill. Active skeletons repaint every
 * frame through an active timer, which Slate runs only while they are painted; inactive ones cost nothing.
 */
class PRISMUI_API SPrismSkeleton : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismSkeleton)
	{
		_Visibility = EVisibility::SelfHitTestInvisible;
	}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetContent(const TSharedRef<SWidget>& InContent);
	void SetParams(const FPrismSkeletonParams& InParams);

	/** The block's size without content; with content, the size on an axis where the content has none (see ComputeDesiredSize). */
	void SetMinSize(const FVector2D& InMinSize);

	void SetActive(bool bInActive);
	bool IsActive() const { return bActive; }

	/** Whether the timer runs: active with a motion. */
	bool IsAnimating() const { return bActive && Params.Motion != EPrismSkeletonMotion::None; }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	void UpdateTimer();
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);
	void RefreshShapes();

	/** Holds the content, so hiding it never touches the visibility the content itself was given. */
	TSharedPtr<SBox> ContentBox;

	FPrismSkeletonParams Params;
	FVector2D MinSize = FVector2D::ZeroVector;
	bool bHasContent = false;
	bool bActive = false;

	/**
	 * Builds and keeps the block's mesh: a white shape, rebuilt only when the size, the scale or the look changes. The
	 * skeleton paints that mesh itself, tinted, and the light as the same triangles cut to the light's band, all in one
	 * custom-verts element: Slate never merges those, so block and light in one element is one draw call, not two.
	 */
	FPrismShapePainter BlockPainter;

	/** Reused between paints, so painting allocates nothing once it has run. Set while painting, hence mutable. */
	mutable TArray<FSlateVertex> ScratchVertices;
	mutable TArray<SlateIndex> ScratchIndices;
	mutable PrismPath::FStrokeMesh LightMesh;

	TWeakPtr<FActiveTimerHandle> Timer;
};
