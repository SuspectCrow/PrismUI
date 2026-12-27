#include "Slate/SPrismRichTextLink.h"

#include "Core/PrismMotion.h"
#include "Core/PrismTheme.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/PrismVisualState.h"
#include "Slate/SPrismShape.h"
#include "Widgets/Text/STextBlock.h"

void SPrismRichTextLink::Construct(const FArguments& InArgs)
{
	Look = InArgs._Look;
	Theme = InArgs._Theme;
	OnClicked = InArgs._OnClicked;

	FTextBlockStyle TextStyle = InArgs._TextStyle;
	if (Look.Normal.bSetContentColor)
	{
		// The shape's content colour reaches the text as its foreground, state by state.
		TextStyle.SetColorAndOpacity(FSlateColor::UseForeground());
	}

	ChildSlot
	[
		SAssignNew(Shape, SPrismShape)
		[
			SNew(STextBlock)
			.Text(InArgs._Text)
			.TextStyle(&TextStyle)
		]
	];
	UpdateLook(false);
}

EPrismWidgetState SPrismRichTextLink::GetStates() const
{
	EPrismWidgetState States = EPrismWidgetState::None;
	if (bHovered)
	{
		States |= EPrismWidgetState::Hovered;
	}
	if (bMousePressed || bKeyPressed)
	{
		States |= EPrismWidgetState::Pressed;
	}
	if (bFocused)
	{
		States |= EPrismWidgetState::Focused;
	}
	return States;
}

void SPrismRichTextLink::UpdateLook(bool bAnimate)
{
	const UPrismTheme* ResolvedTheme = Theme.IsValid() ? Theme.Get() : UPrismTheme::GetBuiltInTheme();
	FPrismVisualState State;
	Look.Resolve(GetStates(), ResolvedTheme, State);
	FPrismResolvedTransition Transition;
	Look.Transition.Resolve(ResolvedTheme, Transition);
	if (bAnimate)
	{
		Shape->TransitionTo(State, Transition);
	}
	else
	{
		Shape->SetVisualState(State);
	}
}

void SPrismRichTextLink::Click()
{
	OnClicked.ExecuteIfBound();
}

void SPrismRichTextLink::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	bHovered = true;
	UpdateLook(true);
}

void SPrismRichTextLink::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	bHovered = false;
	UpdateLook(true);
}

FReply SPrismRichTextLink::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	bMousePressed = true;
	UpdateLook(true);
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SPrismRichTextLink::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || !bMousePressed)
	{
		return FReply::Unhandled();
	}
	bMousePressed = false;
	UpdateLook(true);
	// Like a button: released over the link clicks it, dragged away and released does not.
	if (MyGeometry.IsUnderLocation(MouseEvent.GetScreenSpacePosition()))
	{
		Click();
	}
	return FReply::Handled().ReleaseMouseCapture();
}

void SPrismRichTextLink::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	SCompoundWidget::OnMouseCaptureLost(CaptureLostEvent);
	if (bMousePressed)
	{
		bMousePressed = false;
		UpdateLook(true);
	}
}

FReply SPrismRichTextLink::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept)
	{
		if (!InKeyEvent.IsRepeat())
		{
			bKeyPressed = true;
			UpdateLook(true);
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

FReply SPrismRichTextLink::OnKeyUp(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (bKeyPressed && FSlateApplication::Get().GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Accept)
	{
		bKeyPressed = false;
		UpdateLook(true);
		Click();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyUp(MyGeometry, InKeyEvent);
}

FReply SPrismRichTextLink::OnFocusReceived(const FGeometry& MyGeometry, const FFocusEvent& InFocusEvent)
{
	bFocused = InFocusEvent.GetCause() != EFocusCause::Mouse;
	UpdateLook(true);
	return SCompoundWidget::OnFocusReceived(MyGeometry, InFocusEvent);
}

void SPrismRichTextLink::OnFocusLost(const FFocusEvent& InFocusEvent)
{
	SCompoundWidget::OnFocusLost(InFocusEvent);
	bFocused = false;
	bKeyPressed = false;
	UpdateLook(true);
}

FCursorReply SPrismRichTextLink::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	return FCursorReply::Cursor(EMouseCursor::Hand);
}
