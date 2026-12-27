#include "Gradient/SPrismGradientStrip.h"

#include "Framework/Application/SlateApplication.h"
#include "Gradient/PrismGradientEditSession.h"
#include "Gradient/PrismGradientModel.h"
#include "InputCoreTypes.h"
#include "PrismEditorStyle.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "PrismGradientEditor"

namespace PrismGradientStripPrivate
{
	constexpr float HandleSize = 22.f;
	constexpr float HandleFrame = 3.f;
	/** The tip below a stop's square that points at the strip. */
	constexpr float TipSize = 8.f;
	/** From the top of the squares to the gradient. */
	constexpr float HandleRoom = HandleSize + 7.f;
	constexpr float GradientHeight = 32.f;
	constexpr float MinWidth = 80.f;
	constexpr float PlainHeight = 16.f;
	constexpr float CornerRadius = 3.f;
	/** The gradient is not straight between two stops: it is drawn in steps of this many units. */
	constexpr float SampleStep = 2.f;
	/** Both sides of a stop are drawn, so a hard edge stays hard. */
	constexpr float EdgeStep = 1.e-4f;
	constexpr float OutsideShade = 0.6f;
}

void SPrismGradientStrip::Construct(const FArguments& InArgs, const TSharedRef<FPrismGradientModel>& InModel)
{
	Model = InModel;
	View = InArgs._View;
	OnMenu = InArgs._OnMenu;
}

TSharedPtr<FPrismGradientEditSession> SPrismGradientStrip::GetSession() const
{
	return View.IsValid() ? View->Session.Pin() : nullptr;
}

FFloatInterval SPrismGradientStrip::GetRange() const
{
	// The plain strip shows what the shape shows.
	if (View.IsValid() && Dragged == INDEX_NONE)
	{
		Range = PrismGradientStopEdits::GetShownRange(Model->GetStops());
	}
	return Range;
}

float SPrismGradientStrip::ToX(float Position, float Width) const
{
	const FFloatInterval Shown = GetRange();
	const float Margin = View.IsValid() ? PrismGradientStripPrivate::HandleSize * 0.5f : 0.f;
	return Margin + (Width - 2.f * Margin) * (Position - Shown.Min) / Shown.Size();
}

float SPrismGradientStrip::ToPosition(float X, float Width) const
{
	const FFloatInterval Shown = GetRange();
	const float Margin = View.IsValid() ? PrismGradientStripPrivate::HandleSize * 0.5f : 0.f;
	const float Length = FMath::Max(Width - 2.f * Margin, 1.f);
	return FMath::Clamp(Shown.Min + Shown.Size() * (X - Margin) / Length, Shown.Min, Shown.Max);
}

FVector2D SPrismGradientStrip::ComputeDesiredSize(float) const
{
	using namespace PrismGradientStripPrivate;
	return FVector2D(MinWidth, View.IsValid() ? HandleRoom + GradientHeight : PlainHeight);
}

int32 SPrismGradientStrip::FindStop(FVector2f Point, float Width) const
{
	using namespace PrismGradientStripPrivate;
	if (Point.Y < 0.f || Point.Y >= HandleRoom)
	{
		return INDEX_NONE;
	}
	const TArray<FPrismGradientStop>& Stops = Model->GetStops();
	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		if (FMath::Abs(ToX(Stops[Index].Position, Width) - Point.X) <= HandleSize * 0.5f
			&& (Found == INDEX_NONE || View->Selection.Contains(Index) || !View->Selection.Contains(Found)))
		{
			Found = Index;
		}
	}
	return Found;
}

void SPrismGradientStrip::PaintGradient(const FGeometry& Area, FSlateWindowElementList& OutDrawElements, int32 LayerId, ESlateDrawEffect Effects) const
{
	using namespace PrismGradientStripPrivate;
	const FVector2f Size = Area.GetLocalSize();
	const FFloatInterval Shown = GetRange();
	TArray<float> Places;
	for (float X = 0.f; X < Size.X; X += SampleStep)
	{
		Places.Add(Shown.Min + Shown.Size() * X / Size.X);
	}
	Places.Add(Shown.Max);
	for (const FPrismGradientStop& Stop : Model->GetStops())
	{
		Places.Add(FMath::Clamp(Stop.Position - EdgeStep, Shown.Min, Shown.Max));
		Places.Add(FMath::Clamp(Stop.Position + EdgeStep, Shown.Min, Shown.Max));
	}
	Places.Sort();
	TArray<FSlateGradientStop> Samples;
	Samples.Reserve(Places.Num());
	for (const float Place : Places)
	{
		Samples.Emplace(FVector2f(Size.X * (Place - Shown.Min) / Shown.Size(), 0.f), Model->Evaluate(Place));
	}

	const bool bAlpha = Model->HasAlpha();
	if (bAlpha)
	{
		FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Area.ToPaintGeometry(), FAppStyle::GetBrush("Checkerboard"), Effects);
	}
	// The checkerboard has no round corners: the gradient over it has none either.
	FSlateDrawElement::MakeGradient(OutDrawElements, LayerId + 1, Area.ToPaintGeometry(), MoveTemp(Samples), Orient_Vertical, Effects,
		bAlpha ? FVector4f(0.f) : FVector4f(CornerRadius));

	// The shape shows 0 to 1: what lies outside is darker.
	const auto Shade = [&](float From, float To)
	{
		if (To > From)
		{
			const float Left = Size.X * (From - Shown.Min) / Shown.Size();
			FSlateDrawElement::MakeBox(OutDrawElements, LayerId + 2,
				Area.ToPaintGeometry(FVector2f(Size.X * (To - From) / Shown.Size(), Size.Y), FSlateLayoutTransform(FVector2f(Left, 0.f))),
				PrismEditorStyle::GetBrush(PrismEditorStyle::Solid), Effects, FLinearColor(0.f, 0.f, 0.f, OutsideShade));
		}
	};
	Shade(Shown.Min, 0.f);
	Shade(1.f, Shown.Max);
}

int32 SPrismGradientStrip::PaintStops(const FGeometry& Geometry, FSlateWindowElementList& OutDrawElements, int32 LayerId, ESlateDrawEffect Effects) const
{
	using namespace PrismGradientStripPrivate;
	const FSlateBrush* const Round = PrismEditorStyle::GetBrush(PrismEditorStyle::RoundBox);
	const float Width = Geometry.GetLocalSize().X;
	const TArray<FPrismGradientStop>& Stops = Model->GetStops();
	const auto Paint = [&](int32 Index, int32 Layer)
	{
		const FLinearColor Frame = View->Selection.Contains(Index) ? PrismEditorStyle::Purple : PrismEditorStyle::StopFrame;
		const float Left = ToX(Stops[Index].Position, Width) - HandleSize * 0.5f;
		const FVector2f TipCorner(Left + (HandleSize - TipSize) * 0.5f, HandleSize - TipSize * 0.5f - 1.f);
		FSlateDrawElement::MakeRotatedBox(OutDrawElements, Layer, Geometry.ToPaintGeometry(FVector2f(TipSize), FSlateLayoutTransform(TipCorner)),
			PrismEditorStyle::GetBrush(PrismEditorStyle::Solid), Effects, UE_PI * 0.25f, TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Frame);
		FSlateDrawElement::MakeBox(OutDrawElements, Layer + 1, Geometry.ToPaintGeometry(FVector2f(HandleSize), FSlateLayoutTransform(FVector2f(Left, 0.f))), Round, Effects, Frame);
		FSlateDrawElement::MakeBox(OutDrawElements, Layer + 2,
			Geometry.ToPaintGeometry(FVector2f(HandleSize - 2.f * HandleFrame), FSlateLayoutTransform(FVector2f(Left + HandleFrame, HandleFrame))),
			Round, Effects, Model->ResolveBase(Stops[Index].Color).CopyWithNewOpacity(1.f));
	};
	// Selected ones over the others.
	for (const bool bSelected : { false, true })
	{
		for (int32 Index = 0; Index < Stops.Num(); ++Index)
		{
			if (View->Selection.Contains(Index) == bSelected)
			{
				Paint(Index, LayerId);
				LayerId += 3;
			}
		}
	}
	return LayerId;
}

int32 SPrismGradientStrip::OnPaint(const FPaintArgs&, const FGeometry& AllottedGeometry, const FSlateRect&, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle&, bool bParentEnabled) const
{
	using namespace PrismGradientStripPrivate;
	const ESlateDrawEffect Effects = ShouldBeEnabled(bParentEnabled) ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
	const FVector2f Size = AllottedGeometry.GetLocalSize();
	const FVector2f Corner = View.IsValid() ? FVector2f(HandleSize * 0.5f, HandleRoom) : FVector2f::ZeroVector;
	const FVector2f AreaSize(Size.X - 2.f * Corner.X, Size.Y - Corner.Y);
	if (AreaSize.X <= 0.f || AreaSize.Y <= 0.f || Model->GetStops().IsEmpty())
	{
		return LayerId;
	}
	PaintGradient(AllottedGeometry.MakeChild(AreaSize, FSlateLayoutTransform(Corner)), OutDrawElements, LayerId, Effects);
	LayerId += 3;
	return View.IsValid() ? PaintStops(AllottedGeometry, OutDrawElements, LayerId, Effects) : LayerId;
}

FReply SPrismGradientStrip::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	if (!Session.IsValid())
	{
		return FReply::Unhandled();
	}
	const FVector2f Point = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	const float Width = MyGeometry.GetLocalSize().X;
	const int32 Index = FindStop(Point, Width);
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (Index != INDEX_NONE && !View->Selection.Contains(Index))
		{
			View->Selection.Click(Index, false, false);
		}
		return FReply::Handled();
	}
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	if (Index != INDEX_NONE)
	{
		View->Selection.Click(Index, MouseEvent.IsShiftDown(), MouseEvent.IsControlDown());
		if (!Session->CanEdit())
		{
			return FReply::Handled();
		}
		// Its length for the whole drag.
		GetRange();
		Dragged = Index;
		DragStart = MouseEvent.GetScreenSpacePosition();
		DragOffset = ToX(Session->GetStops()[Index].Position, Width) - Point.X;
		bDragStarted = false;
		return FReply::Handled().CaptureMouse(AsShared());
	}
	if (!Session->CanEdit())
	{
		return FReply::Handled();
	}
	// A new stop is in hand at once: the click and the drag after it are one undo step.
	const float Position = ToPosition(Point.X, Width);
	Session->BeginDrag(LOCTEXT("AddStop", "Add Gradient Stop"));
	Session->Drag([&Session, Position](FPrismGradientEdit& Gradient) { Session->AddStopTo(Gradient, Position); });
	Dragged = Session->GetStops().Num() - 1;
	DragOffset = 0.f;
	bDragStarted = true;
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SPrismGradientStrip::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	const int32 Index = Session.IsValid() && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton
		? FindStop(MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()), MyGeometry.GetLocalSize().X) : INDEX_NONE;
	if (Index == INDEX_NONE)
	{
		// Slate sends a quick second click only as a double click: without this it is lost.
		return OnMouseButtonDown(MyGeometry, MouseEvent);
	}
	View->Selection.Click(Index, false, false);
	Session->PickColor(Index, AsShared());
	return FReply::Handled();
}

FReply SPrismGradientStrip::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	if (Dragged == INDEX_NONE || !Session.IsValid())
	{
		return FReply::Unhandled();
	}
	if (!bDragStarted)
	{
		if (!FSlateApplication::Get().HasTraveledFarEnoughToTriggerDrag(MouseEvent, DragStart))
		{
			return FReply::Handled();
		}
		Session->BeginDrag(LOCTEXT("MoveStop", "Move Gradient Stop"));
		bDragStarted = true;
	}
	const float X = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition()).X + DragOffset;
	const float Position = ToPosition(X, MyGeometry.GetLocalSize().X);
	Session->DragStop(Dragged, [Position](FPrismGradientStop& Stop) { Stop.Position = Position; });
	return FReply::Handled();
}

FReply SPrismGradientStrip::OnMouseButtonUp(const FGeometry&, const FPointerEvent& MouseEvent)
{
	if (MouseEvent.GetEffectingButton() == EKeys::RightMouseButton && View.IsValid())
	{
		OnMenu.ExecuteIfBound(MouseEvent);
		return FReply::Handled();
	}
	if (MouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || Dragged == INDEX_NONE)
	{
		return FReply::Unhandled();
	}
	EndDrag();
	return FReply::Handled().ReleaseMouseCapture();
}

void SPrismGradientStrip::OnMouseCaptureLost(const FCaptureLostEvent&)
{
	EndDrag();
}

void SPrismGradientStrip::EndDrag()
{
	const bool bEnd = bDragStarted;
	Dragged = INDEX_NONE;
	bDragStarted = false;
	if (const TSharedPtr<FPrismGradientEditSession> Session = GetSession(); Session.IsValid() && bEnd)
	{
		Session->EndDrag();
	}
}

FCursorReply SPrismGradientStrip::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	const TSharedPtr<FPrismGradientEditSession> Session = GetSession();
	if (!Session.IsValid() || !Session->CanEdit())
	{
		return FCursorReply::Unhandled();
	}
	const bool bOnStop = Dragged != INDEX_NONE || FindStop(MyGeometry.AbsoluteToLocal(CursorEvent.GetScreenSpacePosition()), MyGeometry.GetLocalSize().X) != INDEX_NONE;
	return FCursorReply::Cursor(bOnStop ? EMouseCursor::ResizeLeftRight : EMouseCursor::Crosshairs);
}

#undef LOCTEXT_NAMESPACE
