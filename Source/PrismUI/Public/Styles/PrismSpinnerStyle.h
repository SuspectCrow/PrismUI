#pragma once

#include "CoreMinimal.h"
#include "Core/PrismEnums.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismSpinnerStyle.generated.h"

/** The design of a spinner: what it draws, its size, colours and speed. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismSpinnerLook
{
	GENERATED_BODY()

	FPrismSpinnerLook();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spinner")
	EPrismSpinnerKind Kind = EPrismSpinnerKind::Ring;

	/** The moving part. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spinner")
	FPrismColor Color;

	/** Ring, Outline, Bar: the still full path behind the moving piece. Opacity 0 hides it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spinner")
	FPrismColor TrackColor;

	/**
	 * Takes the content colour of the widget it sits in (a button's label colour, which follows the button's states)
	 * instead of Color. The track then uses that colour at Track Color's opacity.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spinner")
	bool bUseContentColor = false;

	/** Ring: width and height (the circle's diameter). Outline: width. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "Kind == EPrismSpinnerKind::Ring || Kind == EPrismSpinnerKind::Outline", EditConditionHides))
	FPrismScalar Size = FPrismScalar(24.f);

	/** Outline: height. Different from Size for a rectangle or a stretched polygon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "Kind == EPrismSpinnerKind::Outline", EditConditionHides))
	FPrismScalar Height = FPrismScalar(24.f);

	/** Bar: length of the bar, end to end. Its height is Thickness, plus the wave or the bend. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "Kind == EPrismSpinnerKind::Bar", EditConditionHides))
	FPrismScalar BarLength = FPrismScalar(120.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bar", meta = (EditCondition = "Kind == EPrismSpinnerKind::Bar", EditConditionHides))
	EPrismBarShape BarShape = EPrismBarShape::Straight;

	/** Bar Wave: how far the line goes up and down from its middle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bar", meta = (EditCondition = "Kind == EPrismSpinnerKind::Bar && BarShape == EPrismBarShape::Wave", EditConditionHides))
	FPrismScalar WaveHeight = FPrismScalar(4.f);

	/** Bar Wave: whole waves from end to end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bar", meta = (ClampMin = "0.5", ClampMax = "20", UIMin = "0.5", UIMax = "10", EditCondition = "Kind == EPrismSpinnerKind::Bar && BarShape == EPrismBarShape::Wave", EditConditionHides))
	float WaveCount = 2.f;

	/** Bar Arc: how far the middle rises above the ends; negative dips below them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bar", meta = (EditCondition = "Kind == EPrismSpinnerKind::Bar && BarShape == EPrismBarShape::Arc", EditConditionHides))
	FPrismScalar Bend = FPrismScalar(12.f);

	/** Ring, Outline: width of the line. Bar: height of the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Size", meta = (EditCondition = "Kind != EPrismSpinnerKind::Dots", EditConditionHides))
	FPrismScalar Thickness = FPrismScalar(3.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline", meta = (EditCondition = "Kind == EPrismSpinnerKind::Outline", EditConditionHides))
	EPrismOutlineShape OutlineShape = EPrismOutlineShape::Rectangle;

	/** Outline: how round the corners are. A radius larger than a corner allows is reduced to fit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline", meta = (EditCondition = "Kind == EPrismSpinnerKind::Outline", EditConditionHides))
	FPrismScalar CornerRadius = FPrismScalar(4.f);

	/** Outline Polygon: the number of sides (5 is a pentagon). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline", meta = (ClampMin = "3", ClampMax = "12", UIMin = "3", UIMax = "12", EditCondition = "Kind == EPrismSpinnerKind::Outline && OutlineShape == EPrismOutlineShape::Polygon", EditConditionHides))
	int32 Sides = 5;

	/** Outline Polygon: degrees clockwise. At 0 a corner points up. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Outline", meta = (UIMin = "0", UIMax = "360", EditCondition = "Kind == EPrismSpinnerKind::Outline && OutlineShape == EPrismOutlineShape::Polygon", EditConditionHides))
	float Rotation = 0.f;

	/**
	 * Ring, Outline, Bar: each moving piece's share of the path (its longest, when it grows). On a ring or an outline
	 * the pieces never touch: with several, it is held below each one's share of the lap.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.05", ClampMax = "0.95", UIMin = "0.05", UIMax = "0.95", EditCondition = "Kind != EPrismSpinnerKind::Dots", EditConditionHides))
	float ArcLength = 0.28f;

	/** Ring, Outline, Bar: how many pieces move. Around a ring or an outline they are evenly spaced; along a bar they follow each other. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "1", ClampMax = "6", UIMin = "1", UIMax = "6", EditCondition = "Kind != EPrismSpinnerKind::Dots", EditConditionHides))
	int32 ArcCount = 1;

	/** Bar with several pieces: the space between two, as a share of the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0", ClampMax = "1", UIMin = "0", UIMax = "0.5", EditCondition = "Kind == EPrismSpinnerKind::Bar && ArcCount > 1", EditConditionHides))
	float ArcGap = 0.1f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (EditCondition = "Kind != EPrismSpinnerKind::Dots", EditConditionHides))
	EPrismArcMotion ArcMotion = EPrismArcMotion::Fixed;

	/** Grow: the piece's shortest share of the path. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.01", ClampMax = "0.95", UIMin = "0.01", UIMax = "0.95", EditCondition = "Kind != EPrismSpinnerKind::Dots && ArcMotion == EPrismArcMotion::Grow", EditConditionHides))
	float MinArcLength = 0.05f;

	/** Grow: seconds for the piece to grow and shrink back once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.1", EditCondition = "Kind != EPrismSpinnerKind::Dots && ArcMotion == EPrismArcMotion::Grow", EditConditionHides))
	float GrowCycleTime = 1.4f;

	/** Ring, Outline, Bar: round ends on the moving piece, and on the bar. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (EditCondition = "Kind != EPrismSpinnerKind::Dots", EditConditionHides))
	bool bRoundCaps = false;

	/** Ring, Outline: seconds for one lap. Bar: seconds for the piece to cross the bar once. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Motion", meta = (ClampMin = "0.1", EditCondition = "Kind != EPrismSpinnerKind::Dots", EditConditionHides))
	float RevolutionTime = 0.8f;

	/** Dots: how many. However many, they light up in one wave per round. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (ClampMin = "2", ClampMax = "7", UIMin = "2", UIMax = "7", EditCondition = "Kind == EPrismSpinnerKind::Dots", EditConditionHides))
	int32 DotCount = 3;

	/** Dots: width and height of one dot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (EditCondition = "Kind == EPrismSpinnerKind::Dots", EditConditionHides))
	FPrismScalar DotSize = FPrismScalar(8.f);

	/** Dots: space between two dots. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (EditCondition = "Kind == EPrismSpinnerKind::Dots", EditConditionHides))
	FPrismScalar DotGap = FPrismScalar(6.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (EditCondition = "Kind == EPrismSpinnerKind::Dots", EditConditionHides))
	EPrismDotsMotion DotMotion = EPrismDotsMotion::Bounce;

	/** Dots: seconds for one round, from the first dot lighting up to it lighting up again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dots", meta = (ClampMin = "0.1", EditCondition = "Kind == EPrismSpinnerKind::Dots", EditConditionHides))
	float CycleTime = 1.05f;
};

UCLASS(BlueprintType)
class PRISMUI_API UPrismSpinnerStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismSpinnerLook Look;
};
