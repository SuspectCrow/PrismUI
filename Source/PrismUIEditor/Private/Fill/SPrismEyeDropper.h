#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Takes a colour from anywhere on the screen: a click turns it on, the next one takes the pixel under the mouse. Escape or
 * the right button turns it off again. (The engine's own is private to its colour picker.)
 */
class SPrismEyeDropper : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismEyeDropper) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TFunction<void(const FLinearColor&)> InTake);

	//~ Begin SWidget
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;
	//~ End SWidget

private:
	void TakeAt(const FVector2D& ScreenPosition);

	enum class EStage : uint8
	{
		Off,
		/** The button is still down from the click that turns it on. */
		TurningOn,
		On
	};

	TFunction<void(const FLinearColor&)> Take;
	EStage Stage = EStage::Off;
};
