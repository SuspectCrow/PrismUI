#pragma once

#include "CoreMinimal.h"
#include "Core/PrismMotion.h"
#include "Rendering/PrismShapeDesc.h"
#include "Rendering/PrismShapePainter.h"
#include "Rendering/PrismVisualState.h"
#include "Types/SlateEnums.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class FActiveTimerHandle;

DECLARE_DELEGATE_OneParam(FOnPrismSliderValueChanged, float);
DECLARE_DELEGATE_RetVal(bool, FOnPrismSliderAcceptPress);
DECLARE_DELEGATE_RetVal_OneParam(bool, FOnPrismSliderKeyDown, const FKeyEvent&);

/** Measurements of a slider, resolved to plain values. */
struct FPrismSliderLayout
{
	EOrientation Orientation = Orient_Horizontal;

	/** Size of the track across the slider. */
	float TrackThickness = 4.f;

	FVector2f ThumbSize = FVector2f(16.f, 16.f);

	/** Size along the slider that the widget asks for. A Fill slot stretches it. */
	float Length = 200.f;

	bool operator==(const FPrismSliderLayout& Other) const
	{
		return Orientation == Other.Orientation && TrackThickness == Other.TrackThickness && ThumbSize == Other.ThumbSize && Length == Other.Length;
	}
};

/**
 * A slider drawn with three Prism shapes: a track, the filled part of it, and a thumb.
 *
 * It works on a value from 0 to 1; the owner maps that to its own range. The thumb's look comes from the owner as a
 * visual state and animates between states. Dragging, clicking on the track, the arrow keys and the gamepad's
 * directions all move the value; a step, when set, snaps it. A horizontal slider takes left and right and leaves up
 * and down to navigation, a vertical one the other way round.
 *
 * Accept (Enter, or the gamepad's accept) switches the value keys off and on. Focus arrives with them on; with them
 * off, the slider's own directions navigate too, so a slider in a row of widgets is not a wall.
 */
class PRISMUI_API SPrismSlider : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismSlider)
	{
	}
		/** The user moved the value. Not called for SetValue. */
		SLATE_EVENT(FOnPrismSliderValueChanged, OnValueChanged)
		SLATE_EVENT(FSimpleDelegate, OnDragStarted)
		SLATE_EVENT(FSimpleDelegate, OnDragEnded)
		/** Hover, drag or focus changed: the owner should update the thumb's look. */
		SLATE_EVENT(FSimpleDelegate, OnInteractionChanged)
		/**
		 * Asked on a left press: true means the press stands for accept, not for a pointer, such as a gamepad's accept
		 * that a cursor emulation sends as a click on the slider's centre. It then toggles the value keys instead of
		 * moving the value.
		 */
		SLATE_EVENT(FOnPrismSliderAcceptPress, IsAcceptPress)
		/** Asked first on every key press: true means the owner handled it, for keys the owner binds itself. */
		SLATE_EVENT(FOnPrismSliderKeyDown, OnOwnerKeyDown)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	void SetLayout(const FPrismSliderLayout& InLayout);
	const FPrismSliderLayout& GetLayout() const { return Layout; }
	void SetTrackShape(const FPrismShapeDesc& InShape);
	void SetFillShape(const FPrismShapeDesc& InShape);
	const FPrismShapeDesc& GetFillShape() const { return FillPainter.GetShape(); }

	/** Changes the thumb's look. With a transition it moves there over time. */
	void SetThumbState(const FPrismVisualState& InState, const FPrismResolvedTransition& InTransition = FPrismResolvedTransition());
	const FPrismVisualState& GetThumbState() const { return ThumbCurrent; }
	bool IsThumbTransitioning() const { return ThumbTransition.IsActive(); }
	void AdvanceThumbTransition(float DeltaTime);

	/** Sets the value (0..1) from code. Snapped to the step. */
	void SetValue(float InValue);
	float GetValue() const { return Value; }

	/** The distance between allowed values, as a share of the range. 0 allows every value. */
	void SetStep(float InStep);
	/** How far one key or gamepad press moves a slider without a step. */
	void SetKeyStep(float InKeyStep) { KeyStep = FMath::Clamp(InKeyStep, 0.f, 1.f); }
	/**
	 * A value a slider without a step stops at, as a knob clicks at its middle: a drag that comes near takes it, and a key
	 * press does not jump over it. No hand finds one exact value among all of them otherwise.
	 */
	void SetNotch(TOptional<float> InNotch) { Notch = InNotch; }

	bool IsDragging() const { return bDragging; }

	/** Whether the directions along the slider move the value (true) or navigate away (false). */
	bool AreValueKeysActive() const { return bValueKeysActive; }

	/** Whether Back first switches the value keys off, before the screen gets it. */
	void SetBackEndsAdjusting(bool bInEnds) { bBackEndsAdjusting = bInEnds; }

	/** Switches the value keys off and on, as accept does. */
	void ToggleValueKeys();

	/** Moves the value by a number of steps, as a key press does. Returns false at the end of the range. */
	bool StepBy(int32 Steps);

	/** The value a pointer position (in the slider's local space) stands for. */
	static float ValueFromPosition(const FPrismSliderLayout& Layout, FVector2f SliderSize, FVector2f LocalPosition);

	/** The thumb's centre for a value. */
	static FVector2f ThumbCenterFromValue(const FPrismSliderLayout& Layout, FVector2f SliderSize, float InValue);

	static float Snap(float InValue, float InStep);

	/** The notch when the value is at most NotchReach of the slider's units from it, else the value. */
	static float CatchNotch(const FPrismSliderLayout& Layout, FVector2f SliderSize, float InValue, float InNotch);

	/** Half the width of the notch under the pointer. */
	static constexpr float NotchReach = 4.f;

	//~ SWidget
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent) override;
	virtual void OnFocusLost(const FFocusEvent& InFocusEvent) override;

protected:
	virtual FVector2D ComputeDesiredSize(float LayoutScaleMultiplier) const override;

private:
	/** Sets a value that came from the user and reports it when it changed. */
	void CommitUserValue(float InValue);
	void EndDrag();
	EActiveTimerReturnType HandleThumbTimer(double CurrentTime, float DeltaTime);

	FPrismShapePainter TrackPainter;
	FPrismShapePainter FillPainter;
	FPrismShapePainter ThumbPainter;

	/** The value under the pointer, or the notch near it. */
	float ValueUnderPointer(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const;

	FPrismSliderLayout Layout;
	float Value = 0.f;
	float Step = 0.f;
	float KeyStep = 0.05f;
	TOptional<float> Notch;
	bool bDragging = false;
	bool bValueKeysActive = true;
	bool bBackEndsAdjusting = true;

	FPrismVisualState ThumbCurrent;
	FPrismVisualTransition ThumbTransition;
	FPrismVisualState ThumbScratch;
	TWeakPtr<FActiveTimerHandle> ThumbTimer;

	FOnPrismSliderValueChanged OnValueChanged;
	FSimpleDelegate OnDragStarted;
	FSimpleDelegate OnDragEnded;
	FSimpleDelegate OnInteractionChanged;
	FOnPrismSliderAcceptPress IsAcceptPress;
	FOnPrismSliderKeyDown OnOwnerKeyDown;
};
