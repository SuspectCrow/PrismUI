#include "Fill/SPrismEyeDropper.h"

#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "InputCoreTypes.h"
#include "PrismEditorStyle.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"

#define LOCTEXT_NAMESPACE "PrismFillWindow"

namespace PrismEyeDropperPrivate
{
	constexpr float IconSize = 16.f;
	/** What the engine's own passes for a usual display. */
	constexpr float Gamma = 1.f;
}

void SPrismEyeDropper::Construct(const FArguments&, TFunction<void(const FLinearColor&)> InTake)
{
	Take = MoveTemp(InTake);
	SetToolTipText(LOCTEXT("EyeDropperTip", "Takes a colour from anywhere on the screen: click here, then click the colour. Escape stops."));
	ChildSlot
	.VAlign(VAlign_Center)
	[
		SNew(SImage)
		.Image(FAppStyle::GetBrush("Icons.EyeDropper"))
		.DesiredSizeOverride(FVector2D(PrismEyeDropperPrivate::IconSize))
		.ColorAndOpacity_Lambda([this]()
		{
			return Stage != EStage::Off ? FSlateColor(PrismEditorStyle::Purple) : IsHovered() ? FSlateColor::UseForeground() : FSlateColor::UseSubduedForeground();
		})
	];
}

FReply SPrismEyeDropper::OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	if (Stage == EStage::Off && Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		Stage = EStage::TurningOn;
		return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared(), EFocusCause::Mouse);
	}
	return Stage == EStage::Off ? FReply::Unhandled() : FReply::Handled();
}

FReply SPrismEyeDropper::OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
	if (Stage == EStage::TurningOn)
	{
		Stage = EStage::On;
		return FReply::Handled();
	}
	if (Stage == EStage::Off)
	{
		return FReply::Unhandled();
	}
	Stage = EStage::Off;
	if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		TakeAt(FVector2D(Event.GetScreenSpacePosition()));
	}
	return FReply::Handled().ReleaseMouseCapture();
}

FReply SPrismEyeDropper::OnKeyDown(const FGeometry&, const FKeyEvent& Event)
{
	if (Stage != EStage::Off && Event.GetKey() == EKeys::Escape)
	{
		Stage = EStage::Off;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return FReply::Unhandled();
}

void SPrismEyeDropper::OnMouseCaptureLost(const FCaptureLostEvent&)
{
	// A click in another program's window goes to that window: all that is seen of it here is that the mouse is gone.
	if (Stage == EStage::On)
	{
		TakeAt(FSlateApplication::Get().GetCursorPos());
	}
	Stage = EStage::Off;
}

void SPrismEyeDropper::TakeAt(const FVector2D& ScreenPosition)
{
	Take(FPlatformApplicationMisc::GetScreenPixelColor(ScreenPosition, PrismEyeDropperPrivate::Gamma));
}

FCursorReply SPrismEyeDropper::OnCursorQuery(const FGeometry&, const FPointerEvent&) const
{
	return FCursorReply::Cursor(Stage == EStage::On ? EMouseCursor::EyeDropper : EMouseCursor::Hand);
}

#undef LOCTEXT_NAMESPACE
