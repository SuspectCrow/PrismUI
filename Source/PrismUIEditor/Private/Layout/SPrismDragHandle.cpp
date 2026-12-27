#include "Layout/SPrismDragHandle.h"

#include "InputCoreTypes.h"

namespace PrismDragHandlePrivate
{
	/** The same as the engine's number boxes. */
	constexpr float FastStep = 10.f;
	constexpr float FineStep = 0.1f;
}

void SPrismDragHandle::Construct(const FArguments& InArgs, TSharedRef<const FPrismNumberBoxArgs> InNumber)
{
	Number = MoveTemp(InNumber);
	ChildSlot[InArgs._Content.Widget];
}

SPrismDragHandle::~SPrismDragHandle()
{
	Finish();
}

FReply SPrismDragHandle::OnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	const TOptional<float> Current = Number->Value.Get();
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Current.IsSet())
	{
		return FReply::Unhandled();
	}
	bPressed = true;
	Start = *Current;
	Travel = 0.f;
	PressedAt = Event.GetScreenSpacePosition();
	return FReply::Handled().CaptureMouse(SharedThis(this)).UseHighPrecisionMouseMovement(SharedThis(this));
}

FReply SPrismDragHandle::OnMouseMove(const FGeometry&, const FPointerEvent& Event)
{
	using namespace PrismDragHandlePrivate;
	if (!bPressed)
	{
		return FReply::Unhandled();
	}
	const float Moved = static_cast<float>(Event.GetCursorDelta().X);
	if (Moved != 0.f)
	{
		if (!bDragging)
		{
			bDragging = true;
			Number->Begin();
		}
		Travel += Moved * (Event.IsShiftDown() ? FastStep : Event.IsControlDown() ? FineStep : 1.f);
		float Next = Start + FMath::GridSnap(Travel, Event.IsControlDown() ? FineStep : 1.f);
		if (Number->Min.IsSet() && Next < *Number->Min)
		{
			// Coming back counts from the limit, not from how far past it the mouse went.
			Next = *Number->Min;
			Start = Next;
			Travel = 0.f;
		}
		if (Number->Value.Get() != Next)
		{
			Number->Set(Next);
		}
	}
	return FReply::Handled();
}

FReply SPrismDragHandle::OnMouseButtonUp(const FGeometry&, const FPointerEvent& Event)
{
	if (!bPressed || Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	Finish();
	return FReply::Handled().ReleaseMouseCapture().SetMousePos(PressedAt.IntPoint());
}

void SPrismDragHandle::OnMouseCaptureLost(const FCaptureLostEvent&)
{
	Finish();
}

FCursorReply SPrismDragHandle::OnCursorQuery(const FGeometry&, const FPointerEvent&) const
{
	if (bPressed)
	{
		return FCursorReply::Cursor(EMouseCursor::None);
	}
	return Number->Value.Get().IsSet() && IsEnabled() ? FCursorReply::Cursor(EMouseCursor::ResizeLeftRight) : FCursorReply::Unhandled();
}

void SPrismDragHandle::Finish()
{
	bPressed = false;
	if (bDragging)
	{
		bDragging = false;
		Number->End();
	}
}
