#include "Slate/SPrismNumberButton.h"

#include "Rendering/DrawElements.h"
#include "Slate/SPrismShape.h"
#include "Styles/PrismLook.h"

//~ SPrismNumberSign

void SPrismNumberSign::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	bPlus = InArgs._IsPlus;
}

void SPrismNumberSign::SetSizes(float InSize, float InThickness)
{
	Size = FMath::Max(InSize, 0.f);
	Thickness = FMath::Clamp(InThickness, 0.f, Size);
	Invalidate(EInvalidateWidgetReason::Layout);
}

FVector2D SPrismNumberSign::ComputeDesiredSize(float LayoutScaleMultiplier) const
{
	return FVector2D(Size, Size);
}

int32 SPrismNumberSign::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (Size <= 0.f || Thickness <= 0.f)
	{
		return LayerId;
	}
	const FVector2f Center = AllottedGeometry.GetLocalSize() * 0.5f;
	const FLinearColor Color = InWidgetStyle.GetForegroundColor() * InWidgetStyle.GetColorAndOpacityTint();
	const auto DrawBar = [&](const FVector2f& Top, const FVector2f& BarSize)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, AllottedGeometry.ToPaintGeometry(BarSize, FSlateLayoutTransform(Top)), &FillBrush, ESlateDrawEffect::None, Color);
	};
	DrawBar(Center - FVector2f(Size, Thickness) * 0.5f, FVector2f(Size, Thickness));
	if (bPlus)
	{
		// In two halves beside the line across, so a colour that lets light through is not darker in the middle.
		const float Half = (Size - Thickness) * 0.5f;
		DrawBar(Center - FVector2f(Thickness * 0.5f, Size * 0.5f), FVector2f(Thickness, Half));
		DrawBar(Center + FVector2f(-Thickness * 0.5f, Thickness * 0.5f), FVector2f(Thickness, Half));
	}
	return LayerId;
}

//~ SPrismNumberButton

void SPrismNumberButton::Construct(const FArguments& InArgs)
{
	SetCanTick(false);
	FocusTarget = InArgs._FocusTarget;
	OnPressed = InArgs._OnPressed;
	OnReleased = InArgs._OnReleased;
	OnInteractionChanged = InArgs._OnInteractionChanged;
	ChildSlot
	[
		SAssignNew(Shape, SPrismShape).HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SAssignNew(Sign, SPrismNumberSign).IsPlus(InArgs._IsPlus)
		]
	];
}

void SPrismNumberButton::SetSizes(float Size, float SignSize, float SignThickness)
{
	FPrismSizeConstraints Square;
	Square.bOverrideWidth = Square.bOverrideHeight = true;
	Square.Width = Square.Height = FMath::Max(Size, 0.f);
	Shape->SetSizeConstraints(Square);
	Sign->SetSizes(SignSize, SignThickness);
}

EPrismWidgetState SPrismNumberButton::GetStates(bool bBoxEnabled) const
{
	if (!bBoxEnabled || bAtLimit)
	{
		return EPrismWidgetState::Disabled;
	}
	EPrismWidgetState States = EPrismWidgetState::None;
	if (IsHovered())
	{
		States |= EPrismWidgetState::Hovered;
	}
	if (bPressed)
	{
		States |= EPrismWidgetState::Pressed;
	}
	return States;
}

void SPrismNumberButton::ApplyLook(const FPrismInteractiveLook& Look, const UPrismTheme* Theme, bool bBoxEnabled, bool bAnimate)
{
	FPrismVisualState Target;
	Look.Resolve(GetStates(bBoxEnabled), Theme, Target);
	FPrismResolvedTransition Transition;
	if (bAnimate)
	{
		Look.Transition.Resolve(Theme, Transition);
	}
	Shape->TransitionTo(Target, Transition);
}

FReply SPrismNumberButton::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	bPressed = true;
	OnPressed.ExecuteIfBound();
	OnInteractionChanged.ExecuteIfBound();
	FReply Reply = FReply::Handled().CaptureMouse(AsShared());
	if (const TSharedPtr<SWidget> Target = FocusTarget.Pin())
	{
		Reply.SetUserFocus(Target.ToSharedRef(), EFocusCause::Mouse);
	}
	return Reply;
}

FReply SPrismNumberButton::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return OnMouseButtonDown(MyGeometry, MouseEvent);
}

FReply SPrismNumberButton::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (!bPressed || MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	Release();
	return FReply::Handled().ReleaseMouseCapture();
}

void SPrismNumberButton::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	Release();
}

void SPrismNumberButton::Release()
{
	if (bPressed)
	{
		bPressed = false;
		OnReleased.ExecuteIfBound();
		OnInteractionChanged.ExecuteIfBound();
	}
}

void SPrismNumberButton::OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseEnter(MyGeometry, MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

void SPrismNumberButton::OnMouseLeave(const FPointerEvent& MouseEvent)
{
	SCompoundWidget::OnMouseLeave(MouseEvent);
	OnInteractionChanged.ExecuteIfBound();
}

FCursorReply SPrismNumberButton::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	// Not the text cursor of the box around it.
	return FCursorReply::Cursor(EMouseCursor::Default);
}
