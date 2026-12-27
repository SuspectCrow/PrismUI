#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismLayeredBarStyle.generated.h"

/** One layer of a Prism Layered Bar: what range of the bar it covers and how it looks. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismBarLayer
{
	GENERATED_BODY()

	FPrismBarLayer();

	/** The name the game sets this layer's value with (Set Layer Value). Unique within the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	EPrismBarLayerKind Kind = EPrismBarLayerKind::Fill;

	/** The layer this one is measured from. Attached: a Fill or an Attached layer earlier in the list. Trail: a Fill or an Attached layer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (EditCondition = "Kind == EPrismBarLayerKind::Attached || Kind == EPrismBarLayerKind::Trail", EditConditionHides))
	FName Target;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (EditCondition = "Kind == EPrismBarLayerKind::Attached", EditConditionHides))
	EPrismBarAttachSide Side = EPrismBarAttachSide::Inward;

	/**
	 * Off: the layer is cut out of a shape as long as the bar, so rounded ends stay round only at the bar's ends and
	 * neighbouring layers meet edge to edge. Give the Look the track's corner radii (less the fill padding).
	 * On: the layer is a shape of its own, the size of its range, with the bar's Layer Gap between it and its neighbours.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	bool bOwnShape = false;

	/** Fills, corner radii, strokes and shadows of the layer. For stripes, add an Image fill with T_PrismStripes, Image Fit Tile, over a colour. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer")
	FPrismShapeAppearance Look;

	/** An icon centred on the layer's range, shown while the range is not empty. No image: no icon. Its size is the brush's Image Size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icon")
	FSlateBrush Icon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icon")
	FPrismColor IconColor = FPrismColor(FName(TEXT("Text.Primary")));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Icon")
	EPrismBarIconPlacement IconPlacement = EPrismBarIconPlacement::Above;

	/** The layer's opacity rises and falls while it is visible (poison throbbing). The bar keeps a timer running meanwhile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pulse")
	bool bPulse = false;

	/** Lowest opacity of the pulse, 0 to 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pulse", meta = (EditCondition = "bPulse", ClampMin = "0", ClampMax = "1"))
	float PulseMinOpacity = 0.4f;

	/** Seconds for one pulse, from full to lowest and back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pulse", meta = (EditCondition = "bPulse", ClampMin = "0.05"))
	float PulsePeriod = 1.f;

	/** How the layer moves to a new value. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (EditCondition = "Kind != EPrismBarLayerKind::Trail", EditConditionHides))
	FPrismTransition ValueTransition = FPrismTransition(FName(TEXT("Duration.Normal")), 0.18f, FName(TEXT("Easing.Standard")));

	/** Seconds the trail waits after its target last shrank before it starts to catch up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (EditCondition = "Kind == EPrismBarLayerKind::Trail", EditConditionHides, ClampMin = "0"))
	float TrailDelay = 0.5f;

	/** How fast the trail catches up, in lengths of the whole bar per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layer", meta = (EditCondition = "Kind == EPrismBarLayerKind::Trail", EditConditionHides, ClampMin = "0.01"))
	float TrailSpeed = 0.5f;
};

/** How a marker line across a Prism Layered Bar looks. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismBarMarkerLook
{
	GENERATED_BODY()

	FPrismBarMarkerLook();

	/** Fills, radii, strokes and shadows of the line. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FPrismShapeAppearance Look;

	/** Thickness of the line along the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker", meta = (ClampMin = "0"))
	float Width = 2.f;

	/** How far the line reaches past each edge of the bar. Negative stops it short of the edges. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	float Overhang = 0.f;
};

/** A marker whose place on the bar the game sets by name (Set Marker Value): the stamina an action needs, a threshold. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismBarMarker
{
	GENERATED_BODY()

	/** The name the game sets this marker's value with. Unique within the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Marker", meta = (ShowOnlyInnerProperties))
	FPrismBarMarkerLook Look;
};

/** The design of a layered bar: a track and the layers drawn inside it, bottom to top. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismLayeredBarLook
{
	GENERATED_BODY()

	FPrismLayeredBarLook();

	/** The background the layers are drawn in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar")
	FPrismShapeAppearance Track;

	/** Drawn in list order, the first at the bottom. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar", meta = (TitleProperty = "{Name} ({Kind})"))
	TArray<FPrismBarLayer> Layers;

	/** Size across the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar")
	FPrismScalar Thickness = FPrismScalar(8.f);

	/** Space between the track's edge and the layers, on each side. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar")
	FMargin FillPadding = FMargin(0.f);

	/** A theme number token for each side of Fill Padding. It comes before the number; a side with None keeps its number. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar")
	FPrismSideTokens FillPaddingTokens;

	/** Space between the pieces of a segmented bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar", meta = (ClampMin = "0"))
	float SegmentGap = 4.f;

	/** Space between a layer with Own Shape and its neighbours. Not taken at the ends of the bar or of a segment. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar", meta = (ClampMin = "0"))
	float LayerGap = 2.f;

	/** Space between the bar and the icons above or below it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layered Bar", meta = (ClampMin = "0"))
	float IconSpacing = 4.f;

	/** A tick every this many units of the bar's Max (every 25 health). 0: no ticks. None at the bar's two ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Markers", meta = (ClampMin = "0"))
	float TickInterval = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Markers")
	FPrismBarMarkerLook TickLook;

	/** Markers the game places by name. Drawn above the layers and ticks, in list order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Markers", meta = (TitleProperty = "Name"))
	TArray<FPrismBarMarker> Markers;
};

/** A shared layered bar design: one asset per kind of bar (health with poison and a hunger cap, stamina with a weight cap). */
UCLASS(BlueprintType)
class PRISMUI_API UPrismLayeredBarStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismLayeredBarLook Look;
};
