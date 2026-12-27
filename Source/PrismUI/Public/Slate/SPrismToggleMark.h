#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Core/PrismEnums.h"
#include "Core/PrismMotion.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class FActiveTimerHandle;

/** An icon a mark draws: a texture or a material that someone else keeps loaded. */
struct PRISMUI_API FPrismMarkIcon
{
	FSlateBrush Brush;
	/** Painting checks that it is still there. */
	TWeakObjectPtr<UObject> Resource;
	/** Width over height. */
	float Aspect = 1.f;

	void Set(UObject* InResource, float InAspect);
	bool IsSet() const { return Resource.IsValid(); }
};

/** What a mark draws beyond its built-in design. */
struct PRISMUI_API FPrismMarkLook
{
	/** In place of the check mark or the dot, in the mark's colour. */
	FPrismMarkIcon Mark;
	float MarkSize = 0.7f;

	/** The switch's thumb. Not set: the foreground colour, as the other marks. */
	TOptional<FLinearColor> ThumbColor;

	/** On the switch's thumb, on and off. */
	FPrismMarkIcon ThumbOn;
	FPrismMarkIcon ThumbOff;
	FLinearColor ThumbIconColor = FLinearColor::Black;
	float ThumbIconSize = 0.6f;

	/** Space between the thumb and the track's edge, in Slate units. */
	float ThumbInset = 2.f;
};

/**
 * The mark inside an indicator: a check mark that draws itself, a dot that grows, or a switch thumb that slides.
 *
 * How far "on" it is, is one number from 0 to 1 that can animate. The mark is drawn in the foreground colour, so
 * the shape around it (its content colour) decides the colour, state by state. It fills whatever room it is given
 * and asks for none. It ticks only while the number is moving.
 */
class PRISMUI_API SPrismToggleMark : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismToggleMark)
		: _Kind(EPrismIndicatorKind::Check)
	{
		_Visibility = EVisibility::HitTestInvisible;
	}
		SLATE_ARGUMENT(EPrismIndicatorKind, Kind)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetKind(EPrismIndicatorKind InKind);
	EPrismIndicatorKind GetKind() const { return Kind; }

	void SetLook(const FPrismMarkLook& InLook);
	const FPrismMarkLook& GetLook() const { return Look; }

	/** Sets how far on the mark is (0..1). With a transition it moves there over time; an instant one jumps. */
	void SetAmount(float InAmount, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());

	/** The amount shown right now (mid-way while animating). */
	float GetAmount() const { return Amount; }
	float GetTargetAmount() const { return TargetAmount; }
	bool IsAnimating() const { return bAnimating; }

	/** Moves the animation forward. The active timer calls this; tests may call it directly. */
	void AdvanceTime(float DeltaTime);

	/** Where the switch thumb sits for an amount, in a mark of the given size: its top-left corner and its diameter. */
	static void ComputeThumb(FVector2f MarkSize, float InAmount, FVector2f& OutPosition, float& OutDiameter, float Inset = 2.f);

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	EActiveTimerReturnType HandleTimer(double CurrentTime, float DeltaTime);

	EPrismIndicatorKind Kind = EPrismIndicatorKind::Check;
	FPrismMarkLook Look;
	float Amount = 0.f;
	float TargetAmount = 0.f;
	float StartAmount = 0.f;
	float Elapsed = 0.f;
	bool bAnimating = false;
	FPrismResolvedTransition Transition;

	/** A box rounded to half its height: a circle when it is square. Used for the dot and the thumb. */
	FSlateRoundedBoxBrush RoundBrush = FSlateRoundedBoxBrush(FLinearColor::White);

	TWeakPtr<FActiveTimerHandle> Timer;
};
